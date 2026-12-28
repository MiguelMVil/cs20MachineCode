// storage of data
int memory[16] = {
    0b0000, // [0]  0000 | inst[15]: 0101
    0b0001, // [1]  0001 | unchanged
    0b0101, // [2]  0010 | unchanged
    0b1010, // [3]  0011 | unchanged
    0b0111, // [4]  0100 | unchanged
    0b1001, // [5]  0101 | unchanged
    0b1111, // [6]  0110 | unchanged
    0b0011, // [7]  0111 | unchanged
    0b0000, // [8]  1000 | inst[0]: 1010, inst[1]: 1010 (NOP)
    0b0000, // [9]  1001 | inst[2]: 1011
    0b0000, // [10] 1010 | inst[3]: 1111, inst[4]: 0010
    0b0000, // [11] 1011 | inst[5]: 1000, inst[6]: 1000 (NOP)
    0b0000, // [12] 1100 | inst[7]: 1110
    0b0000, // [13] 1101 | inst[8]: 1111, inst[14]: 1111 (UNDEF)
    0b0000, // [14] 1110 | inst[9]: 1101, inst[10]: 1001
    0b0000, // [15] 1111 | inst[11]: 1000, inst[12]: 1101, inst[13]: 1101 (UNDEF)
};

// opcode + destination, op1, op2
// OPERAND A ||| OPERAND B ||| OPCODE ||| ANSWER

unsigned int instructions[16] = {
    0b0001100000010010, // 0001 ||| 0101 ||| 0001 ||| 1010 [ 0]
    0b0000100000100011, // 0001 ||| 0101 ||| 0001 ||| 1010 [ 1]
    0b1100100110000001, // 1010 ||| 0001 ||| 1100 ||| 1011 [ 2]
    0b0010101000101001, // 0101 ||| 1011 ||| 0010 ||| 1111 [ 3]
    0b1011101000110110, // 1010 ||| 0110 ||| 1011 ||| 0010 [ 4]
    0b0100101101000001, // 0111 ||| 0001 ||| 0100 ||| 1000 [ 5]
    0b1000101101001111, // 0111 ||| 1111 ||| 1000 ||| 1000 [ 6]
    0b0101110001001010, // 0000 ||| 0010 ||| 0101 ||| 1110 [ 7]
    0b1101110101100001, // 0000 ||| 0001 ||| 1101 ||| 1111 [ 8]
    0b0110111000000111, // 0000 ||| 1101 ||| 0110 ||| 1101 [ 9]
    0b1110111011100100, // 1101 ||| 1100 ||| 1110 ||| 1001 [10]
    0b0011111110111100, // 1000 ||| 1110 ||| 0011 ||| 1000 [11]
    0b1010111111110101, // 1000 ||| 0101 ||| 1010 ||| 1101 [12]
    0b0111111100100011, // 0101 ||| 1010 ||| 0111 ||| 1101 [13]
    0b1111110100010101, // 0001 ||| 0101 ||| 1111 ||| 1111 [14]
    0b1001000001111010, // 0011 ||| 1010 ||| 1001 ||| 0101 [15]
};

// 'input' pins
int CLOCK = 13;
int OPERANDS = 12;
int OPCODE = 11;
int EXECUTE = 2; // button

// run stuff
int curr_pointer = 0;
volatile bool pending_run = false;


void setup() {
  // setting input loading
  pinMode(CLOCK, OUTPUT);
  pinMode(OPERANDS, OUTPUT);
  pinMode(OPCODE, OUTPUT);
  pinMode(EXECUTE, INPUT);

  Serial.flush();
  Serial.begin(9600);

  // setting output loading (10, 9, 8, 7)
  for (int i = 7; i < 11; i++) {
    pinMode(i, INPUT);
  }

  // make sure initial state of registers is all 0
  for (int i = 0; i < 8; i++) {
    digitalWrite(OPERANDS, LOW);
    digitalWrite(OPCODE, LOW);

    delay(10);
    digitalWrite(CLOCK, HIGH);
    delay(10);
    digitalWrite(CLOCK, LOW);
  }

  attachInterrupt(digitalPinToInterrupt(EXECUTE), press, RISING);
}

void press() {
  pending_run = true;
}

void parseData(int *arr, int instruction) {
  for (int i = 3; i >= 0; i--) { // filling in the array from right to left
    int val = 0;
    int toAdd = 1;
    for (int k = 0; k < 4; k++) {
      if (instruction & 1) {
        val += toAdd;
      }

      toAdd *= 2;
      instruction >>= 1;
    }

    arr[i] = val;
  }
}

void pushData(int opcode, int op1, int op2) {
  for (int c = 0; c < 8; c++) { // 8 clock pulses
    digitalWrite(OPCODE, LOW);
    digitalWrite(OPERANDS, LOW);

    if (c < 4) { // first four pulses, it does 2
      digitalWrite(OPERANDS, op2 & 1);
      op2 >>= 1;
    } else {
      digitalWrite(OPERANDS, op1 & 1);
      op1 >>= 1;
    }

    digitalWrite(OPCODE, opcode & 1);
    opcode >>= 1;

    delay(10);
    digitalWrite(CLOCK, HIGH);
    delay(10);
    digitalWrite(CLOCK, LOW);
  }

}

int readOutput() {
  int ret = 0;
  int toAdd = 1;

  for (int i = 7; i < 11; i++) {
    if (digitalRead(i)) {
      ret += toAdd;
    }

    toAdd *= 2;
  }

  return ret;
}

// print helper
void printBits(unsigned int val, int bits) {
  for (int b = bits - 1; b >= 0; b--) {
    Serial.print((val >> b) & 1);
  }
}

void printMemoryState(int pc, unsigned int instruction, int memory[]) {
  static const char* opNames[8] = {
    "NOP", "NOT", "OR", "AND", "ADD", "NEG", "SUB", "UNDEF"
  };

  int opcode = (instruction >> 12) & 0xF;
  int dest = (instruction >> 8) & 0xF;
  int op1 = (instruction >> 4) & 0xF;
  int op2 =  instruction & 0xF;

  int baseOp = opcode & 0b0111;
  bool isImm = (opcode & 0b1000) != 0;
  bool writesMem = (baseOp != 0 && baseOp != 7);

  // Clear terminal screen and move cursor to top-left (row 1, col 1)
  for (int n = 0; n < 50; n++) {
   Serial.println();
  }

  // header info for curr instruction
  Serial.println("==========================================");
  Serial.print("INSTR [");
  Serial.print(pc);
  Serial.print("]: ");
  printBits(opcode, 4); Serial.print(" ");
  printBits(dest, 4);   Serial.print(" ");
  printBits(op1, 4);    Serial.print(" ");
  printBits(op2, 4);    Serial.println();

  Serial.print("Decoded  : ");
  Serial.print(opNames[baseOp]);
  Serial.print(isImm ? " (imm)" : " (mem)");
  Serial.print(" | Dest: ");
  printBits(dest, 4);
  Serial.print(" [");
  Serial.print(dest);
  Serial.println("]");
  Serial.println("==========================================");

  // Memory dump
  Serial.println("Addr  Idx   Data");
  Serial.println("------------------");
  for (int i = 0; i < 16; i++) {
    printBits(i, 4);
    Serial.print(i < 10 ? "  [ " : "  [");
    Serial.print(i);
    Serial.print("]  ");
    printBits(memory[i] & 0xF, 4);

    if (i == dest) {
      if (writesMem) {
        Serial.print("  <-- WRITTEN");
      } else {
        Serial.print("  <-- NO WRITE (");
        Serial.print(opNames[baseOp]);
        Serial.print(")");
      }
    }
    Serial.println();
  }
  Serial.println("==========================================");
}

void runInstruction() {
  int instruction = instructions[curr_pointer];
  int instArr[4];
  parseData(instArr, instruction); // get the instructions

  if (instArr[0] == 0 || instArr[0] == 8 || instArr[0] == 15 || instArr[0] == 7) {
    printMemoryState(curr_pointer, instruction, memory);
    curr_pointer = (curr_pointer + 1) % 16;
    return;
  }
  // normal implementation

  int memAdd = instArr[1];
  int op1 = memory[instArr[2]];
  int op2;
  if (instArr[0] & 8) { // if opcode is 1XXX
    op2 = instArr[3];
  } else {
    op2 = memory[instArr[3]];
  }

  pushData(instArr[0], op1, op2); // push the data to the hardware

  delay(5); // jic may weird propagation delay sa circuit or something

  int ans = readOutput(); // read the computed val
  memory[memAdd] = ans; // store the new thing in memory

  printMemoryState(curr_pointer, instruction, memory);

  curr_pointer = (curr_pointer + 1) % 16;
}


void loop() {
  if (pending_run) {
    delay(25);
    if (digitalRead(EXECUTE) == HIGH) { // if legit na press
        runInstruction();

        while (digitalRead(EXECUTE) == HIGH) {} // dito lang siya until marelease
        delay(25); 
    }
    pending_run = false;
  }
}

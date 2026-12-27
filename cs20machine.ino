// storage of data
int memory[16] = {
    0b0001,
    0b1111, 
    0b0000,
    0b0000,
    0b0000,
    0b0000,
    0b0000,
    0b0000,
    0b0000,
    0b0000,
    0b0000,
    0b0000,
    0b0000,
    0b0000,
    0b0000,
    0b0000,
};

// opcode + destination, op1, op2

unsigned int instructions[16] = {
    0b0001000000000001,
    0b0101000000000000,
    0b0000000000000000,
    0b0000000000000000,
    0b0000000000000000,
    0b0000000000000000,
    0b0000000000000000,
    0b0000000000000000,
    0b0000000000000000,
    0b0000000000000000,
    0b0000000000000000,
    0b0000000000000000,
    0b0000000000000000,
    0b0000000000000000,
    0b0000000000000000,
    0b0000000000000000,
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

void printState() {
  Serial.flush();
  int len_mem = 16;

  Serial.println("-- Memory State --");
  for (int i=0; i<len_mem; i++){
    Serial.print("Address ");
    Serial.print(i);
    Serial.print(": ");
    Serial.println(memory[i], BIN);
  }

}

void runInstruction() {
  int instruction = instructions[curr_pointer];
  int instArr[4];
  parseData(instArr, instruction); // get the instructions
  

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

  curr_pointer = (curr_pointer + 1) % 16;

  printState();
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

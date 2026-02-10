/* 
Caellum Yip Hoi - Lee
TEJ4M1
Final Project Connect 4
This program uses the PCB buttons and an RGB Matrix to emulate games of connect 4. 
Controls: SW1 to start the game, SW2 button to stop the game.
SW4 and SW6 buttons to move cursor left and right respectively, SW5 to drop a piece.
Players alternate dropping pieces until one wins by connecting 4 horizontally, vertically, or diagonally. 
Press the UP Button in the menu to play against a bot. 
*/


#define BUTTON_1 39
#define BUTTON_2 40
#define BUTTON_3 38
#define BUTTON_4 41
#define BUTTON_5 50
#define BUTTON_6 51
bool startMenu = true;
int playerTurn = false;  //false for P1, true for P2
int grid[7][8] = { 0 };  // 6 rows, 7 columns (0 = empty, 1 = Player 1, 2 = Player 2)
int currentColumn = 3;   // Column selector starts in the middle
int oldInput = 0;
int buttonInput = 0;
bool playing = false;
bool playingAI = false;
void setup() {
  DDRA = B11111111;
  DDRC = B11111111;
  DDRK = B11111111;
  DDRL = B11111111;

  PORTA = B00000000;  // ROWs -> 1 for on
  PORTC = B00000000;  // RED -> 0 is on
  PORTL = B00000000;  // GREEN -> 0 is on
  PORTK = B00000000;  // BLUE -> 0 is on

  pinMode(BUTTON_1, INPUT_PULLUP);
  pinMode(BUTTON_2, INPUT_PULLUP);
  pinMode(BUTTON_3, INPUT_PULLUP);
  pinMode(BUTTON_4, INPUT_PULLUP);
  pinMode(BUTTON_5, INPUT_PULLUP);
  pinMode(BUTTON_6, INPUT_PULLUP);

  Serial.begin(9600);
}



void loop() {
  if (startMenu == true) {
    startDisplay();
  } else {
    playConnect4();
  }
}


void startDisplay() {
  int C4_pattern[8] = {
    B11111111,
    B00011110,
    B01111110,
    B01111110,
    B01110000,
    B01110110,
    B00010110,
    B11111111
  };


  for (int row = 0; row < 8; row++) {
    PORTA = 1 << row;         // Activate current row by bitwise shift
    PORTC = B11111111;        // Remove the red
    PORTL = C4_pattern[row];  //Green C4
    PORTK = B11111111;        // REmove the blue

    delay(2);  // Delay is present but small to stop the lights from flashing
    if (checkInput() == 5) {
      startMenu = false;
      playing = true;
      return;
    } else if (checkInput() == 1) {  //AI Mode
      startMenu = false;
      playingAI = true;
      return;
    }
  }
}

void playConnect4() {
  while (playing || playingAI) {
    displayGrid();

    int input = checkInput();
    if (input == 3 && buttonInput != 3) {  // LEFT
      buttonInput = 3;
      if (currentColumn > 0) currentColumn--;
    } else if (input == 4 && buttonInput != 4) {  // RIGHT
      if (currentColumn <= 6) currentColumn++;
      buttonInput = 4;
    } else if (input == 2 && buttonInput != 2) {  //DOWN (Dropping a piece)
      dropPiece(currentColumn);
      if (playingAI) {
        botMove();
      }
      buttonInput = 2;
    } else if (input == 6 && buttonInput != 6) {  // STOP Button (Reset Game)
      resetGame();
      buttonInput = 6;
      return;
    } else if (input == 0) {
      buttonInput = 0;
    }
    delay(5);
  }
}

void botMove() {
  int aiColumn = findBestMove();  // AI decides where to play
  dropPiece(aiColumn);
}

int findBestMove() {
  for (int col = 0; col < 7; col++) {
    if (canWin(col, 2)) return col;  // AI wins
  }
  for (int col = 0; col < 7; col++) {
    if (canWin(col, 1)) return col;  // Block Player 1
  }

  int col = random(0, 7);
  while (!grid[6][col] == 0) {
    col = random(0, 7);
  }
  return col;
}

bool canWin(int column, int player) {
  for (int row = 0; row < 7; row++) {
    if (grid[row][column] == 0) {
      grid[row][column] = player;  // Temporarily place piece
      bool win = checkWin(row, column, player);
      grid[row][column] = 0;  // Undo move
      if (win) {
        return true;
      }
    }
  }
  return false;
}



void resetGame() {
  for (int r = 0; r < 7; r++) {
    for (int c = 0; c < 8; c++) {
      grid[r][c] = 0;  // Clear grid
    }
  }
  playerTurn = false;  // Reset Player 1 as first turn
  startMenu = true;    // Go back to start screen
  playing = false;     // Stop playing loop (runs during playConnect4 function)
  playingAI = false;
  currentColumn = 3;
}

void displayGrid() {

  for (int row = 0; row < 7; row++) {  // Rows 0 to 6 for the actual grid, 7 is cursor

    byte rowGreen = B11111111;  // Player 1 (Green)
    byte rowBlue = B11111111;   // Player 2 (Blue)

    // Display each column in this row
    for (int col = 0; col < 8; col++) {
      if (grid[row][col] == 1) {
        rowGreen &= ~(1 << col);  // Player 1 (Green) piece
      } else if (grid[row][col] == 2) {
        rowBlue &= ~(1 << col);  // Player 2 (Blue) piece
      }
    }

    // Set active row
    PORTA = 1 << row;

    // Update LED states for this row
    PORTL = rowGreen;
    PORTK = rowBlue;

    delay(1);  // Slightly longer delay for visibility
  }

  // Draw the cursor in top row (Row 0)
  PORTA = B10000000;  // Activate Row 0 (top row)
  PORTL = B11111111;
  PORTK = B11111111;
  if (playerTurn == false) {  // If its player one's turn, use green cursor
    PORTL &= ~(1 << currentColumn);
  } else {  // If its player two's turn, use blue cursor
    PORTK &= ~(1 << currentColumn);
  }
  delay(2);  // Allow the cursor to be visible
}



void dropPiece(int column) {
  // Find the first empty row in the selected column (starting from the bottom)
  for (int row = 0; row <= 6; row++) {  // Start from the bottom row (row 6)
    if (grid[row][column] == 0) {       // Empty spot found
      // Drop the piece: 1 for Player 1, 2 for Player 2
      if (playerTurn == false) {
        grid[row][column] = 1;
        Serial.print("Player 1 dropping a piece in column ");
      } else {
        grid[row][column] = 2;
        Serial.print("Player 2 dropping a piece in column ");
      }
      Serial.println(column);

      if (checkWin(row, column, playerTurn)) {
        delay(1000);
        resetGame();
        return;
      }

      // Switch players after dropped piece

      playerTurn = !playerTurn;

      // Stop once piece is dropped
      return;
    }
  }
  // If the above conditions dont run it means theres no space left in that column
  Serial.println("No space left in this column!");
}

bool checkWin(int lastRow, int lastCol, int player) {
  int playerNum = player + 1;
  // Directions table consists of {row offset, col offset}
  int directions[4][2] = {
    { 0, 1 },  // Horizontal Right
    { 1, 0 },  // Vertical Down
    { 1, 1 },  // Diagonal Right-Down
    { 1, -1 }  // Diagonal Left-Down
  };

  for (int d = 0; d < 4; d++) {
    int count = 1;  //To account for the dropped piece
    int row = lastRow;
    int col = lastCol;

    // Checking in the positive direction of all the offsets
    // Adding the coordinates to integers and then checking that spot on the grid
    for (int i = 1; i < 4; i++) {
      row += directions[d][0];
      col += directions[d][1];
      if (row < 0 || row >= 7 || col < 0 || col >= 8 || grid[row][col] != playerNum) {
        i = 4;
      } else {
        count++;
      }
    }

    // Reset and check in the opposite direction by subtracting instead of adding
    row = lastRow;
    col = lastCol;
    for (int i = 1; i < 4; i++) {
      row -= directions[d][0];
      col -= directions[d][1];
      if (row < 0 || row >= 7 || col < 0 || col >= 8 || grid[row][col] != playerNum) {
        i = 4;
      } else {
        count++;
      }
    }

    // If 4 or more in a row then that player won
    if (count >= 4) {
      Serial.print("Player ");
      Serial.print(playerNum);
      Serial.println(" wins!");
      displayWinner(playerNum);

      return true;
    }
  }
  return false;
}

void displayWinner(int playerNum) {
  PORTC = B11111111;
  PORTL = B11111111;
  PORTK = B11111111;
  int P1_pattern[8] = {
    B11111111,
    B01111110,
    B01111110,
    B01111110,
    B00011110,
    B01011110,
    B00011110,
    B11111111  //This just says P1
  };
  int P2_pattern[8] = {
    B11111111,
    B01111000,
    B01111011,
    B01111011,
    B00011000,
    B01011110,
    B00011000,
    B11111111  //This just says P2
  };

  if (playerNum == 1) {
    for (int i = 0; i < 500; i++) {
      for (int row = 0; row < 8; row++) {
        PORTA = 1 << row;
        PORTC = B11111111;        // No red(Can remove red entirely if cant find any other use for it)
        PORTL = P1_pattern[row];  // Display "P1" in GREEN
        PORTK = B11111111;        // No blue
        delay(1);
      }
    }
  } else if (playerNum == 2) {
    for (int i = 0; i < 500; i++) {
      for (int row = 0; row < 8; row++) {
        PORTA = 1 << row;
        PORTC = B11111111;        // No red
        PORTL = B11111111;        // No green
        PORTK = P2_pattern[row];  // Display "P2" in GREEN
        delay(1);
      }
    }
  }
}
int checkInput() {
  int input = 0;  //Simple reading of buttons
  if (digitalRead(BUTTON_3) == LOW) {
    input = 1;  // UP
  } else if (digitalRead(BUTTON_5) == LOW) {
    input = 2;  // DOWN
  } else if (digitalRead(BUTTON_6) == LOW) {
    input = 3;  // RIGHT
  } else if (digitalRead(BUTTON_4) == LOW) {
    input = 4;  // LEFT
  } else if (digitalRead(BUTTON_1) == LOW) {
    input = 5;  //START
  } else if (digitalRead(BUTTON_2) == LOW) {
    input = 6;  //STOP
  }

  return input;
}

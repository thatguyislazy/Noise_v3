//LCD Intro

void lcdClear(){
  lcd.clear();
}

void lcdWelcome(){
  lcdClear();
  lcd.setCursor(0,0);
  lcd.print("--------------------");
  lcd.setCursor(0,1);
  lcd.print("       WELCOME      ");
  lcd.setCursor(0,2);
  lcd.print("                    ");
  lcd.setCursor(0,3);
  lcd.print("--------------------");
}


void lcdTitle(){
  lcdClear();
  lcd.setCursor(0,0);
  lcd.print(" N.O.I.S.E.: Noise  ");
  lcd.setCursor(0,1);
  lcd.print("  Observation and   ");
  lcd.setCursor(0,2);
  lcd.print("     Intelligent    ");
  lcd.setCursor(0,3);
  lcd.print("  Sound Evaluation  ");
}

void lcdMembersA(){
  lcdClear();
  lcd.setCursor(0,0);
  lcd.print("      Members:      ");
  lcd.setCursor(0,1);
  lcd.print("Carl Dominict, Ahron");
  lcd.setCursor(0,2);
  lcd.print("Allison, Arabella,  ");
  lcd.setCursor(0,3);
  lcd.print("Charlz Benedict, Jed");
}

void lcdMembersB(){
  lcdClear();
  lcd.setCursor(0,0);
  lcd.print("--------------------");
  lcd.setCursor(0,1);
  lcd.print("     Cyrus John     ");
  lcd.setCursor(0,2);
  lcd.print(" Trisha, Cristopher ");
  lcd.setCursor(0,3);
  lcd.print("--------------------");
}
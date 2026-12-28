#include <LiquidCrystal.h>
#include <EEPROM.h>

#define BUTTON_OK 7
#define BUTTON_CANCEL 6
#define BUTTON_PREV 9
#define BUTTON_NEXT 8
#define EE_SETAT 0x42

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

enum Menus {
  MENU_MAIN = 0,
  MENU_TSET = 1,        
  MENU_TINCALZIRE = 2,  
  MENU_TMENTINERE = 3,  
  MENU_TRACIRE = 4,     
  MENU_KP = 5,          
  MENU_KI = 6,          
  MENU_KD = 7,          
  MENU_MAX_NUM = 8
};

enum Buttons {
  EV_OK,
  EV_CANCEL,
  EV_NEXT,
  EV_PREV,
  EV_NONE,
  EV_MAX_NUM
};

void state_machine(enum Menus menu, enum Buttons button);
Buttons GetButtons(void);
void print_menu(enum Menus menu);

typedef void(stare_meniu_handler)(void);

int s = 50, m = 59, h = 23, f;

double T_set = 50;
double T_incalzire = 50;
double T_mentinere = 50;
double T_racire = 20;
double kp = 20;
double ki = 20;
double kd = 20;
float temp_q = 0;
int afis_modificare;

double *params[MENU_MAX_NUM] = {
  NULL,
  &T_set,
  &T_incalzire,
  &T_mentinere,
  &T_racire,
  &kp,
  &ki,
  &kd
};

Menus scroll_menu = MENU_MAIN;
Menus current_menu = MENU_MAIN;

void save_params(void) {
  EEPROM.put(1, T_set);
  EEPROM.put(5, T_incalzire);
  EEPROM.put(9, T_mentinere);
  EEPROM.put(13, T_racire);
  EEPROM.put(17, kp);
  EEPROM.put(21, ki);
  EEPROM.put(25, kd);
  EEPROM.update(0, EE_SETAT);
}

void load_params(void) {
  if (EEPROM.read(0) != EE_SETAT) {
    save_params();
    return;
  }
  EEPROM.get(1, T_set);
  EEPROM.get(5, T_incalzire);
  EEPROM.get(9, T_mentinere);
  EEPROM.get(13, T_racire);
  EEPROM.get(17, kp);
  EEPROM.get(21, ki);
  EEPROM.get(25, kd);
}

void enter_menu(void) {
  current_menu = scroll_menu;
}

void go_home(void) {
  scroll_menu = MENU_MAIN;
  current_menu = scroll_menu;
  load_params();
}

void go_next(void) {
  scroll_menu = (Menus)((int)scroll_menu + 1);
  scroll_menu = (Menus)((int)scroll_menu % MENU_MAX_NUM);
}

void go_prev(void) {
  scroll_menu = (Menus)((int)scroll_menu - 1 + MENU_MAX_NUM);
  scroll_menu = (Menus)((int)scroll_menu % MENU_MAX_NUM);
}

void inc_double() {
  (*params[current_menu])++;
}

void dec_double() {
  (*params[current_menu])--;
}

void save() {
  save_params();
  go_home();
  lcd.clear();
  lcd.print("SALVAT!");
  delay(500);
}

stare_meniu_handler *sm[MENU_MAX_NUM][EV_MAX_NUM] = {
  // events: OK , CANCEL , NEXT, PREV
  { enter_menu, go_home, go_next, go_prev },  // MENU_MAIN
  { save, go_home, inc_double, dec_double },  // MENU_TSET
  { save, go_home, inc_double, dec_double },  // MENU_TINCALZIRE
  { save, go_home, inc_double, dec_double },  // MENU_TMENTINERE
  { save, go_home, inc_double, dec_double },  // MENU_TRACIRE
  { save, go_home, inc_double, dec_double },  // MENU_KP
  { save, go_home, inc_double, dec_double },  // MENU_KI
  { save, go_home, inc_double, dec_double },  // MENU_KD
};

void print_menu(enum Menus menu) {

  lcd.clear();
  switch (menu) {
    case MENU_KP:
      lcd.print("KP = ");
      lcd.print(kp);
      break;
    case MENU_KI:
      lcd.print("KI = ");
      lcd.print(ki);
      break;
    case MENU_KD:
      lcd.print("KD = ");
      lcd.print(kd);
      break;
    case MENU_TSET:
      lcd.print("TEMP_SET =");
      lcd.setCursor(0, 1);
      lcd.print(T_set);
      break;
    case MENU_TINCALZIRE:
      lcd.print("TEMP_INCALZIRE =");
      lcd.setCursor(0, 1);
      lcd.print(T_incalzire);
      break;
    case MENU_TMENTINERE:
      lcd.print("TEMP_MENTINERE = ");
      lcd.setCursor(0, 1);
      lcd.print(T_mentinere);
      break;
    case MENU_TRACIRE:
      lcd.print("TEMP_RACIRE = ");
      lcd.setCursor(0, 1);
      lcd.print(T_racire);
      break;
    case MENU_MAIN:
      afis_modificare = 1;
    default:
      lcd.print("PS 2026-2027");
      break;
  }
  if (current_menu != MENU_MAIN && afis_modificare) {
    lcd.setCursor(0, 1);
    afis_modificare = 0;
    lcd.print("modifica");
    delay(500);
  }
}

void state_machine(enum Menus menu, enum Buttons button) {
  sm[menu][button]();
}

Buttons GetButtons(void) {
  enum Buttons ret_val = EV_NONE;
  if (digitalRead(BUTTON_OK)) {
    ret_val = EV_OK;
  } else if (digitalRead(BUTTON_CANCEL)) {
    ret_val = EV_CANCEL;
  } else if (digitalRead(BUTTON_NEXT)) {
    ret_val = EV_NEXT;
  } else if (digitalRead(BUTTON_PREV)) {
    ret_val = EV_PREV;
  }
  Serial.print(ret_val);
  return ret_val;
}

void initADC() {
  ADCSRA |= (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
  ADMUX |= (1 << REFS1) | (1 << REFS0);
  ADCSRA |= (1 << ADEN);
}

uint16_t read_adc() {
  ADMUX &= 0xF0;
  ADCSRA |= (1 << ADSC);
  while (ADCSRA & (1 << ADSC))
    ;
  return ADC;
}

void initTimer1() {
  TCCR1A = 0;
  TCCR1B = 0;
  TCCR1B |= (1 << WGM12);
  TCCR1B |= (1 << CS12);
  OCR1A = 62499;
  TIMSK1 |= (1 << OCIE1A);
  sei();
}

ISR(TIMER1_COMPA_vect) {
  s++;
  f = 1;
  if (s >= 60) {
    m++;
    s = 0;
  }
  if (m >= 60) {
    h++;
    m = 0;
  }
  if (h >= 24) {
    h = 0;
  }
}

void caractere2(int x) {
  if (x < 10) {
    lcd.print('0');
  }
  lcd.print(x);
}

void setup() {
  load_params();
  initADC();
  initTimer1();
  lcd.begin(16, 2);
  pinMode(6, INPUT);
  digitalWrite(6, LOW);  // pull-down
  pinMode(7, INPUT);
  digitalWrite(7, LOW);  // pull-down
  pinMode(8, INPUT);
  digitalWrite(8, LOW);  // pull-down
  pinMode(9, INPUT);
  digitalWrite(9, LOW);  // pull-down
}

void loop() {
  /*
    nu am gasit lm35 in tinkercad
    (tmp36 are offset de 500mv fata de lm35,de aia ii -50)
    int t = read_adc() * 110.0 / 1024.0 - 50.0;
    */

  volatile Buttons event = GetButtons();
  if (event != EV_NONE) {
    state_machine(current_menu, event);
  }
  print_menu(scroll_menu);
  delay(500);
}
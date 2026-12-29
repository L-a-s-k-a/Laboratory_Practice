#include <stdint.h>
#include "init.h"

#define DOP 0   // 0 - основное задание, 1 - доп задание

// переменные глобальные, чтобы смотреть в STMViewer
int counter3 = 0;       // режим кнопок 1 и 2
int counter1and2 = 0;   // сколько светодиодов горит

int main(void){

GPIO_Init_CMSIS_LB1();

if (DOP == 1) {
    dop_zadanie();
}

while(1){

// кнопка 3 меняет режим
if(BUTTON_3 != 0){
    delay(TIME_DELAY);
    if(BUTTON_3 != 0){
        while(BUTTON_3 != 0){
        }
        counter3++;
    }
}

if (counter3>1) {
    counter3=0;
 }

// режим 0: кнопка 2 прибавляет, кнопка 1 убавляет
if (counter3==0) {
   if(BUTTON_2 != 0){
    delay(TIME_DELAY);
    if(BUTTON_2 != 0){
        while(BUTTON_2 != 0) {}
        counter1and2++;
    }
 }
  if (counter1and2>6) {
    counter1and2=6;
 }

if(BUTTON_1 != 0){
    delay(TIME_DELAY);
    if(BUTTON_1 != 0) {
        while (BUTTON_1 != 0){}
    counter1and2--;
    }
 }
  if (counter1and2<0) {
    counter1and2=0;
 }

}

// режим 1: кнопка 1 прибавляет, кнопка 2 убавляет
if (counter3==1) {
   if(BUTTON_1 != 0){
    delay(TIME_DELAY);
    if(BUTTON_1 != 0){
        while(BUTTON_1 != 0){}
        counter1and2++;
    }
 }
  if (counter1and2>6) {
    counter1and2=6;
 }

if(BUTTON_2 != 0){
    delay(TIME_DELAY);
    if(BUTTON_2 != 0) {
        while(BUTTON_2 != 0){}
        counter1and2--;
    }
 }
  if (counter1and2<0) {
    counter1and2=0;
 }

}

if (counter1and2==0) {
    /* сигналы на всех светодиодах равны 0 */
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR13);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR9);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR11);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR14);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR13);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR15);
}
else if (counter1and2==1){
    /* сигнал на светодиоде 1 равен единице, на всех остальных светодиодах равны 0 */
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS13);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR9);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR11);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR14);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR13);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR15);
}
else if (counter1and2==2){
    /* сигналы на светодиодах 1 и 2 равны единице, на всех остальных светодиодах равны 0 */
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS13);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS9);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR11);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR14);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR13);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR15);
}
else if (counter1and2==3){
    /* сигналы на светодиодах 1,2,3 равны единице, на всех остальных светодиодах равны 0 */
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS13);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS9);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS11);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR14);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR13);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR15);
}
else if (counter1and2==4){
    /* сигналы на светодиодах 1,2,3,4 равны единице, на всех остальных светодиодах равны 0 */
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS13);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS9);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS11);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS14);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR13);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR15);
}
else if (counter1and2==5){
    /* сигналы на светодиодах 1,2,3,4,5 равны единице, на всех остальных светодиодах равны 0 */
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS13);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS9);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS11);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS14);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS13);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR15);
}
else if (counter1and2==6){
    /* сигналы на всех светодиодах равны единице */
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS13);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS9);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS11);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS14);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS13);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS15);
}

}

}

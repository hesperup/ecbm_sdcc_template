#include "ecbm_core.h"
#include "oled.h"

/*------------------------------------OLED接线定义------------------------------------
12864 OLED(SSD1306) 软件SPI四线接法,改接线只改这五个宏:
    OLED引脚    功能       单片机引脚(本板QX-MINI51, STC8H2KxxU)
    VCC        电源       VCC(板载3V3或5V,看屏的耐压)
    GND        地         GND
    D0         SCK时钟    P0.7
    D1         MOSI数据   P0.6
    RES        复位       P0.5
    DC         命令/数据  P2.0
    CS         片选       P2.1
------------------------------------------------------------------------------------*/
#define OLED_PIN_SCK   D07   //OLED D0  -> P0.7
#define OLED_PIN_MOSI  D06   //OLED D1  -> P0.6
#define OLED_PIN_RES   D05   //OLED RES -> P0.5
#define OLED_PIN_DC    D20   //OLED DC  -> P2.0
#define OLED_PIN_CS    D21   //OLED CS  -> P2.1

oled_def oled;   //OLED器件信息包。

/*-------------------------------------------------------
在 (x,y) 处显示一串字符。y是页号,每页8行像素,12864共8页。
oled_char/oled_set_pos都是单字节写,库内部的CS控制只覆盖oled_init/
oled_fill/oled_windows,所以单字节写之前必须自己把CS拉低,写完拉高。
(为了省ROM,本项目不用oled_printf,它会拉进vsprintf/float几千字节。)
-------------------------------------------------------*/
void oled_str(oled_def * dev,u8 x,u8 y,char * s){
    while(*s){
        oled_char(dev,x,y,*s++);
        x+=6;
    }
}
void oled_show_demo(void){
    gpio_out(OLED_PIN_CS,0);                        //拉低片选,开始一次传输。
    oled_str(&oled,0,0,"ECBM 12864 OLED");
    oled_str(&oled,0,1,"STC8H2K SOFT SPI");
    oled_str(&oled,0,3,"D0=SCK:P07 D1:P06");
    oled_str(&oled,0,4,"RES:P05 DC:P20 CS:P21");
    oled_str(&oled,0,5,"409902649@QQ.COM");
    gpio_out(OLED_PIN_CS,1);                        //拉高片选,结束传输。
}
void main(void){
    system_init();
    //---------------------OLED初始化(软件SPI,128x64,显示模式4)---------------------//
    oled_set_soft_spi(&oled,OLED_PIN_SCK,OLED_PIN_MOSI,OLED_PIN_DC,OLED_PIN_RES,OLED_PIN_CS);
    oled_init       (&oled,128,64,0,0,4);   //长128,高64,X/Y偏移0,显示模式4。
    oled_show_demo();                       //显示一帧静态画面。
    //--------------------------------------------------------------------------//
    while(1){
    }
}
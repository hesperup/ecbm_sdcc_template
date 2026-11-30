#include "ecbm_core.h"
#include "oled.h"

/*------------------------------------OLED接线定义------------------------------------
12864 OLED(SSD1306) 软件SPI四线:
    VCC->VCC  GND->GND  D0->P0.7(SCK)  D1->P0.6(MOSI)
    RES->P0.5  DC->P2.0  CS->P2.1
------------------------------------------------------------------------------------*/
#define OLED_PIN_SCK   D07
#define OLED_PIN_MOSI  D06
#define OLED_PIN_RES   D05
#define OLED_PIN_DC    D20
#define OLED_PIN_CS    D21

/*------------------------------------COM复用行数------------------------------------
oled_set_com(dev,N-1)设置SSD1306驱动的COM行数(命令0xA8,N-1)。
64=整屏128x64。调小(比如48/56)会让屏幕底部对应的行不驱动。
用途:某些廉价0.96"面板底部有条带状物理噪声(显存写0也照样有),
把噪声条带切出可见区即可。本项目文字都在前48行(前6页)内。
用页标尺(黑白8行条纹)定位噪声所在页后,把这里设成"文字底部+1页",
例如噪声从第6页(行48)开始就填48,噪声从第7页(行56)开始就填56。
------------------------------------------------------------------------------*/
#define OLED_COM_ROWS 64

oled_def oled;

/*-------------------------------------------------------
在 (x,y) 处显示一串字符。y是页号,每页8行像素。
oled_char/oled_set_pos都是单字节写,库内的CS控制只覆盖oled_init/
oled_fill/oled_windows,所以连续写之前必须自己把CS拉低,写完拉高。
(为省ROM没用oled_printf,它会拉进vsprintf/float几千字节。)
-------------------------------------------------------*/
void oled_str(oled_def * dev,u8 x,u8 y,char * s){
    while(*s){
        oled_char(dev,x,y,*s++);
        x+=6;
    }
}
void oled_show_demo(void){
    gpio_out(OLED_PIN_CS,0);
    oled_str(&oled,0,0,"ECBM 12864 OLED");
    oled_str(&oled,0,1,"STC89C52RC SOFT SPI");
    oled_str(&oled,0,3,"D0=SCK:P07 D1:P06");
    oled_str(&oled,0,4,"RES:P05 DC:P20 CS:P21");
    oled_str(&oled,0,5,"ECBM OLED DEMO OK");
    gpio_out(OLED_PIN_CS,1);
}
void main(void){
    system_init();
    delay_ms(200);                  //等OLED模块上电稳定再初始化(模块比MCU慢上电时,
                                    //oled_init内的100ms复位延时不足,会黑屏)。
    //---------------------OLED初始化(软件SPI,128x64,显示模式4)---------------------//
    oled_set_soft_spi(&oled,OLED_PIN_SCK,OLED_PIN_MOSI,OLED_PIN_DC,OLED_PIN_RES,OLED_PIN_CS);
    oled_init       (&oled,128,64,0,0,4);        //长128,高64,X/Y偏移0,显示模式4。
    #if (OLED_COM_ROWS<64)
    oled_set_com    (&oled,OLED_COM_ROWS-1);     //按需裁掉底部噪声条带。
    #endif
    //--------------------------------------------------------------------------//
    oled_show_demo();                       //显示静态画面。
    while(1){
    }
}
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
64=整屏128x64。调小会让屏幕底部对应的行不驱动。
2026-11-30实测:本项目面板底部"雪花"不是物理artifact,而是显存个别页
没被可靠清除(页标尺固件逐页显式写全部8页后无雪花),所以保持64即可,
不需要切COM。若换屏后仍有点状噪声条带,再把这里改成48/56等值试验。
------------------------------------------------------------------------------*/
#define OLED_COM_ROWS 64

oled_def oled;

/*-------------------------------------------------------
逐页显式清屏。不依赖oled_fill的水平寻址自动跨页,而是每页都
set_pos+写128字节,保证8个页全部被可靠清掉。
(实测:只靠oled_init内一次oled_fill(0)时,屏幕底部会出现残留雪花;
逐页显式写后消失。)
-------------------------------------------------------*/
void oled_clear_all(void){
    u8 x,y;
    for(y=0;y<8;y++){
        gpio_out(OLED_PIN_CS,0);
        oled_set_pos(&oled,0,y);
        for(x=0;x<128;x++){
            oled_write(&oled,oled_dat,0x00);
        }
        gpio_out(OLED_PIN_CS,1);
    }
}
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
    oled_clear_all();                       //逐页显式清屏,清掉出厂残留雪花。
    oled_show_demo();                       //显示静态画面。
    while(1){
    }
}
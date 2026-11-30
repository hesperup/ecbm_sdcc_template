#include "ecbm_core.h"
#include "oled.h"

/*------------------------------------OLED接线定义(SPI模式)-----------------------
12864 OLED(SSD1306) 软件SPI四线:
    VCC->VCC  GND->GND  D0->P0.7(SCK)  D1->P0.6(MOSI)
    RES->P0.5  DC->P2.0  CS->P2.1
----------------------------------------------------------------------------------*/
#define OLED_PIN_SCK   D07
#define OLED_PIN_MOSI  D06
#define OLED_PIN_RES   D05
#define OLED_PIN_DC    D20
#define OLED_PIN_CS    D21

/*------------------------------------COM复用行数------------------------------------
64=整屏128x64。2026-11-30实测:底部"雪花"不是面板artifact,而是显存个别页
没被显式写过(逐页显式清屏后无雪花),所以保持64。
------------------------------------------------------------------------------*/
#define OLED_COM_ROWS 64

/*------------------------------------UART调试开关------------------------------------
UART1走P3.0(RXD)/P3.1(TXD)(89C52无引脚映射SFR,库里的P36/P37映射设置是空操作),
板载USB-CDC直连宿主机,9600波特。
发送用自制定节拍putc(写SBUF+delay_ms(2)),不依赖库的xdata发送缓冲和中断,
避免89C52上xdata失效的风险。uart_init只用来配SCON和波特率。
置0可省ROM。OLED_UART_LOG开时的启动日志约300字节ROM。
----------------------------------------------------------------------------------*/
#define OLED_UART_LOG_EN 1

oled_def oled;

void uart1_receive_callback(void){}
void uart1_send_callback   (void){}
#if defined(SDCC) || defined(__SDCC)
void nvic_uart1_function(void) __interrupt (4);
#endif

#if (OLED_UART_LOG_EN)
/* 定节拍发送:9600波特1.04ms/字节,写SBUF后等2ms自然发完。 */
void my_putc(u8 ch){
    SBUF=ch;
    delay_ms(2);
}
void my_puts(u8 * s){
    while(*s){ my_putc(*s++); }
}
#endif

/*-------------------------------------------------------
逐页显式清屏。不依赖oled_fill的水平寻址自动跨页,而是每页都
set_pos+写128字节,保证8个页全部被可靠清掉(实测清掉出厂残留雪花)。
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
    #if (OLED_UART_LOG_EN)
    uart_init();
    #endif
    delay_ms(200);                  //等OLED模块上电稳定再初始化。
    //---------------------OLED初始化(软件SPI,128x64,显示模式4)---------------------//
    oled_set_soft_spi(&oled,OLED_PIN_SCK,OLED_PIN_MOSI,OLED_PIN_DC,OLED_PIN_RES,OLED_PIN_CS);
    oled_init       (&oled,128,64,0,0,4);
    #if (OLED_COM_ROWS<64)
    oled_set_com    (&oled,OLED_COM_ROWS-1);
    #endif
    //--------------------------------------------------------------------------//
    oled_clear_all();                       //逐页显式清屏,清掉出厂残留雪花。
    oled_show_demo();                       //显示静态画面。
    #if (OLED_UART_LOG_EN)
    my_puts("\r\nECBM OLED SPI MODE READY\r\n");
    my_puts("PINS: SCK=P07 MOSI=P06 RES=P05 DC=P20 CS=P21\r\n");
    my_puts("MODE4 128X64 PAGE-CLEAR OK\r\n");
    #endif
    while(1){
    }
}
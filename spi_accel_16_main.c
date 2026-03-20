#include <SI_EFM8BB52_Register_Enums.h>
#include <stdio.h>

void delay(unsigned short cnt)
{
  unsigned short num;

  for (num=0; num<cnt; num++)
  {
    volatile unsigned short n;  // prevent compiler omission

    for (n=0; n<0x00FF; n++) {}
  }
}

void send(unsigned char ch)
{
  SBUF0 = ch;

  while (!SCON0_TI);  // wait until transmitted
  SCON0_TI=0;
}

void init_uart0(void)
{
  // SYSCLK = HFOSC0 = 24.5 MHz
  // SYSCLK = SYSCLK / 1
  CLKSEL = 0;
  // Timer 0/1 SYSCLK
  CKCON0 = (1 << 3);

  // LED
  P1MDIN |= (1 << 4);   // CAUTION: DIN off = AIN on = DOUT off
  P1MDOUT |= (1 << 4);

  // UART and Timer 1
  // P0.4 - UART0 TX - PUSH_PULL (not needed here because of status LED)
  // P0.5 - UART0 RX - OPEN_DRAIN
  P0MDIN |= (1 << 4);   // CAUTION: DIN off = AIN on = DOUT off
  // P0MDOUT |= (1 << 4);
  // P0MDIN |= (1 << 5);   // CAUTION: DIN off = AIN on = DOUT off

  // UART mode %01 = 8-bit data
  SCON0 = 0x40;
  // SCON0 |= (1 << 4);    // CAUTION: Receive enable
  // Timer 1 mode 2
  TMOD |= 0x20;
  // Baud rate with SYSCLK
  TH1 = -105; // 24.5 MHz / 105 = 233333 / 2 = 116667 (115200 Baud 0.1% error)
  TL1 = -105;
  // Timer 1 start
  TCON_TR1 = 1;

  XBR0 |= (1 << (0));   // cross-bar enable UART0 pins
  XBR2 |= (1 << (6));   // cross-bar enable all pins
  WDTCN = 0xDE; WDTCN = 0xAD;   // disable watchdog passcode
}

void SiLabs_Startup (void)
{
}

sbit SCK  = P1^0;
sbit MISO = P1^1;
sbit MOSI = P1^2;
sbit CS   = P1^3;

unsigned char read_devid_ad(void)
{
    unsigned char idx;
    unsigned char cmd;
    unsigned char address;
    unsigned char d = 0;

    CS = 0;  // Select the sensor
    _nop_();

    // 1. Send SPI command: 0x0B (Read Register)
    cmd = 0x0B;
    for (idx = 0; idx < 8; idx++) {
        MOSI = (cmd & 0x80) ? 1 : 0;  // Send MSB first
        SCK = 1;
        _nop_();
        SCK = 0;
        _nop_();
        cmd <<= 1;
    }

    // 2. Send register address: 0x00 (DEVID_AD register)
    address = 0x00;
    for (idx = 0; idx < 8; idx++) {
        MOSI = (address & 0x80) ? 1 : 0;
        SCK = 1;
        _nop_();
        SCK = 0;
        _nop_();
        address <<= 1;
    }

    // 3. Read back 8 bits (data)
    for (idx = 0; idx < 8; idx++) {
        SCK = 1;
        _nop_();
        d <<= 1;
        if (MISO)
            d |= 1;
        SCK = 0;
        _nop_();
    }

    CS = 1;  // Deselect the sensor
    _nop_();

    return d;
}

short read_x_axis(void)
{
    unsigned char idx;
    unsigned char cmd;
    unsigned char address;
    unsigned char x_low = 0;
    unsigned char x_high = 0;
    short x_axis = 0;

    CS = 0;  // Select the sensor
    _nop_();

    // 1. Send SPI command: 0x0B (Read Register)
    cmd = 0x0B;
    for (idx = 0; idx < 8; idx++) {
        MOSI = (cmd & 0x80) ? 1 : 0;
        SCK = 1;
        _nop_();
        SCK = 0;
        _nop_();
        cmd <<= 1;
    }

    // 2. Send register address: 0x0E (XDATA_L)
    address = 0x0E;
    for (idx = 0; idx < 8; idx++) {
        MOSI = (address & 0x80) ? 1 : 0;
        SCK = 1;
        _nop_();
        SCK = 0;
        _nop_();
        address <<= 1;
    }

    // 3. Read x_low byte
    for (idx = 0; idx < 8; idx++) {
        SCK = 1;
        _nop_();
        x_low <<= 1;
        if (MISO)
            x_low |= 1;
        SCK = 0;
        _nop_();
    }

    // 4. Read x_high byte
    for (idx = 0; idx < 8; idx++) {
        SCK = 1;
        _nop_();
        x_high <<= 1;
        if (MISO)
            x_high |= 1;
        SCK = 0;
        _nop_();
    }

    CS = 1;  // Deselect the sensor
    _nop_();

    // 5. Combine bytes into signed 12-bit value
    x_axis = (x_high << 8) | x_low;
    x_axis = x_axis >> 4; // Lower 4 bits are sign extension

    if (x_axis & 0x0800) {  // Check 12th bit
        x_axis |= 0xF000;   // Sign extend if needed
    }

    return x_axis;
}

void adxl363_write_register(unsigned char address, unsigned char value)
{
    unsigned char idx;
    unsigned char cmd;

    CS = 0;
    _nop_();

    // Send Write Command (0x0A)
    cmd = 0x0A;
    for (idx = 0; idx < 8; idx++) {
        MOSI = (cmd & 0x80) ? 1 : 0;
        SCK = 1;
        _nop_();
        SCK = 0;
        _nop_();
        cmd <<= 1;
    }

    // Send Address
    for (idx = 0; idx < 8; idx++) {
        MOSI = (address & 0x80) ? 1 : 0;
        SCK = 1;
        _nop_();
        SCK = 0;
        _nop_();
        address <<= 1;
    }

    // Send Data
    for (idx = 0; idx < 8; idx++) {
        MOSI = (value & 0x80) ? 1 : 0;
        SCK = 1;
        _nop_();
        SCK = 0;
        _nop_();
        value <<= 1;
    }

    CS = 1;
    _nop_();
}

short read_axis(unsigned char low_address){
  unsigned char idx;
  unsigned char cmd;
  unsigned char address;
  unsigned char data_low = 0;
  unsigned char data_high = 0;
  short axis = 0;

  CS = 0;
  _nop_();

  // Send Read Command (0x0B)
  cmd = 0x0B;
  for (idx = 0; idx < 8; idx++) {
      MOSI = (cmd & 0x80) ? 1 : 0;
      SCK = 1; _nop_();
      SCK = 0; _nop_();
      cmd <<= 1;
  }

  // Send starting address (e.g., XDATA_L, YDATA_L, or ZDATA_L)
  address = low_address;
  for (idx = 0; idx < 8; idx++) {
      MOSI = (address & 0x80) ? 1 : 0;
      SCK = 1; _nop_();
      SCK = 0; _nop_();
      address <<= 1;
  }

  // Read low byte
  for (idx = 0; idx < 8; idx++) {
      SCK = 1; _nop_();
      data_low <<= 1;
      if (MISO) data_low |= 1;
      SCK = 0; _nop_();
  }

  // Read high byte
  for (idx = 0; idx < 8; idx++) {
      SCK = 1; _nop_();
      data_high <<= 1;
      if (MISO) data_high |= 1;
      SCK = 0; _nop_();
  }

  CS = 1;
  _nop_();

  // Combine into 12-bit signed value
  axis = ((short)data_high << 8) | data_low;
  axis = axis >> 4;  // Shift 4 bits

  if (axis & 0x0800) {  // If sign bit (bit 11) is set
      axis |= 0xF000;   // Sign extend to 16 bits
  }

  return axis;
}

void init_adxl(void)
{
  // SCK P1.0
  P1MDIN |= (1 << 0); P1MDOUT |= (1 << 0);
  // MISO P1.1
  P1MDIN |= (1 << 1);
  // MOSI P1.2
  P1MDIN |= (1 << 2); P1MDOUT |= (1 << 2);
  // CS P1.3
  P1MDIN |= (1 << 3); P1MDOUT |= (1 << 3);

  CS = 1;   // power off
}


sbit LED = P1^4;

int main (void)
{
  // unsigned char devid;

  short x_axis, y_axis, z_axis;
  char buffer[10];
  unsigned int i;

  init_uart0();
  init_adxl();

  delay(1000);
  // SOFT RESET
  adxl363_write_register(0x52, 0x1F);

  delay(1000);

  // MEASURING MODE
  adxl363_write_register(0x2D, 0x02);

  delay(1000);

  while (1) {

      // toggle LED
      LED ^= 1;

      // devid = read_devid_ad();

      x_axis = read_axis(0x0E);
      y_axis = read_axis(0x10);
      z_axis = read_axis(0x12);

      // Display X
      send('X'); send(':'); send(' ');
      if (x_axis < 0) { send('-'); x_axis = -x_axis; }
      buffer[0] = '0' + (x_axis / 1000);
      buffer[1] = '0' + (x_axis / 100) % 10;
      buffer[2] = '0' + (x_axis / 10) % 10;
      buffer[3] = '0' + (x_axis % 10);
      buffer[4] = ' ';  // Space between values
      buffer[5] = '\0';
      for (i = 0; buffer[i] != '\0'; i++) { send(buffer[i]); }

      // Display Y
      send('Y'); send(':'); send(' ');
      if (y_axis < 0) { send('-'); y_axis = -y_axis; }
      buffer[0] = '0' + (y_axis / 1000);
      buffer[1] = '0' + (y_axis / 100) % 10;
      buffer[2] = '0' + (y_axis / 10) % 10;
      buffer[3] = '0' + (y_axis % 10);
      buffer[4] = ' ';
      buffer[5] = '\0';
      for (i = 0; buffer[i] != '\0'; i++) { send(buffer[i]); }

      // Display Z
      send('Z'); send(':'); send(' ');
      if (z_axis < 0) { send('-'); z_axis = -z_axis; }
      buffer[0] = '0' + (z_axis / 1000);
      buffer[1] = '0' + (z_axis / 100) % 10;
      buffer[2] = '0' + (z_axis / 10) % 10;
      buffer[3] = '0' + (z_axis % 10);
      buffer[4] = '\n';
      buffer[5] = '\0';
      for (i = 0; buffer[i] != '\0'; i++) { send(buffer[i]); }

//      // Send label FOR ONLY X
//      send('X');
//      send(':');
//      send(' ');
//
//      // Send signed value (basic: assume range -2048 to +2047)
//      if (x_axis < 0) {
//          send('-');
//          x_axis = -x_axis;
//      }
//
//      buffer[0] = 0x30 + (x_axis / 1000);
//      buffer[1] = 0x30 + (x_axis % 1000) / 100;
//      buffer[2] = 0x30 + (x_axis % 100) / 10;
//      buffer[3] = 0x30 + (x_axis % 10);
//      buffer[4] = '\n';
//      buffer[5] = '\0';  // End string
//
//      for (i = 0; buffer[i] != '\0'; i++) {
//          send(buffer[i]);
//      }

      // send('D');
      // send('E');
      // send('V');
      // send('I');
      // send('D');
      // send(':');
      // send(' ');

      // send(((devid >> 4) & 0x0F) + ((devid >> 4) < 10 ? '0' : 'A' - 10));
      // send((devid & 0x0F) + ((devid & 0x0F) < 10 ? '0' : 'A' - 10));
      // send('\n');

      delay(1000);
  }                             // Spin forever
}

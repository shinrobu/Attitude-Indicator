/*****************************************************************//**
 * @file main_video_test.cpp
 *
 * @brief Basic test of 4 basic i/o cores
 *
 * @author p chu
 * @version v1.0: initial release
 *********************************************************************/

#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480
#define BALL_RADIUS 115
#define BORDER 25

#define SINK_THRESHOLD 45
#define BANK_THRESHOLD 60

//#define _DEBUG
#include "chu_init.h"
#include "gpio_cores.h"
#include "vga_core.h"
#include "sseg_core.h"
#include "ps2_core.h"

#include "accelerometer.cpp"
#include "horizon_core.cpp"

const int BLACK = 0x000;
const int WHITE = 0xFFF;
const int GREEN = 0x0F0;
const int YELLOW = 0xFFB;

const int TEMP = 0x1B6;
const int REPLACE = 0x008;

void test_start(GpoCore *led_p) {
   int i;

   for (i = 0; i < 20; i++) {
      led_p->write(0xff00);
      sleep_ms(50);
      led_p->write(0x0000);
      sleep_ms(50);
   }
}

/**
 * check bar generator core
 * @param bar_p pointer to Gpv instance
 */
void bar_check(GpvCore *bar_p) {
   bar_p->bypass(0);
   sleep_ms(3000);
}

/**
 * check osd core
 * @param osd_p pointer to osd instance
 */
void osd_check(OsdCore *osd_p) {
   osd_p->set_color(WHITE, BLACK); // dark gray/green
   osd_p->bypass(0);
   osd_p->clr_screen();
   for (int x = 0; x < 79; x += 2) {
	   for (int y = 0; y < 30; y += 2) {
		   osd_p->wr_char(x, y, (char)((x+y) % 10 + '0'));
		   sleep_ms(50);
	   }
   }
//   for (int i = 0; i < 64; i++) {
//      osd_p->wr_char(8 + i, 20, i);
//      osd_p->wr_char(8 + i, 21, 64 + i, 1);
//   }
   sleep_ms(5000);
}

/**
 * test frame buffer core
 * @param frame_p pointer to frame buffer instance
 */
void frame_check(FrameCore *frame_p) {
//	int dx, dy;

    frame_p->bypass(0);
    frame_p->clr_screen(REPLACE); // set screen to black

//    for (int x = SCREEN_WIDTH - BALL_RADIUS; x < SCREEN_WIDTH + BALL_RADIUS; x++) {
//    	dx = x - SCREEN_WIDTH / 2;
//	    for (int y = 0; y < SCREEN_HEIGHT; y++) {
//	    	dy = y - SCREEN_HEIGHT / 2;
//	    	if ((dx*dx + dy*dy) < (BALL_RADIUS * BALL_RADIUS)) {
//	    		frame_p->wr_pix(x, y, dy < 0 ? BLUE : ORANGE);
//	    	}
//	   }
//   }


//   for (int i = 0; i < 10; i++) {
//      frame_p->clr_screen(0x008);  // dark green
//      for (int j = 0; j < 20; j++) {
//         x = rand() % 640;
//         y = rand() % 480;
//         color = rand() % 512;
//         frame_p->plot_line(400, 200, x, y, color);
//      }
//      sleep_ms(300);
//   }
   sleep_ms(10000);
}


// external core instantiation
GpoCore led(get_slot_addr(BRIDGE_BASE, S2_LED));
GpiCore sw(get_slot_addr(BRIDGE_BASE, S3_SW));
FrameCore frame(FRAME_BASE);
GpvCore bar(get_sprite_addr(BRIDGE_BASE, V7_BAR));
//GpvCore gray(get_sprite_addr(BRIDGE_BASE, V6_GRAY));
SpriteCore ghost(get_sprite_addr(BRIDGE_BASE, V3_GHOST), 1024);
SpriteCore mouse(get_sprite_addr(BRIDGE_BASE, V1_MOUSE), 1024);
OsdCore osd(get_sprite_addr(BRIDGE_BASE, V2_OSD));
SsegCore sseg(get_slot_addr(BRIDGE_BASE, S8_SSEG));

HorizonCore horizon(get_sprite_addr(BRIDGE_BASE, V6_GRAY));

SpiCore spi(get_slot_addr(BRIDGE_BASE, S9_SPI));
Ps2Core ps2(get_slot_addr(BRIDGE_BASE, S11_PS2));
Accelerometer accel = Accelerometer(&spi);


// Weighted Average function
float wAvg(float a, float b, float aWeight, float bWeight) {
	return (a * aWeight + b * bWeight) / (aWeight + bWeight);
}

// faster way of plotting a line
void lazyLine(int x1, int y1, int x2, int y2, int points, int color) {
	frame.wr_pix(x1, y1, color);
	frame.wr_pix(x2, y2, color);
	for (int i = 1; i < points; i++) {
		frame.wr_pix(
				round(wAvg(x1, x2, i, points - i)),
				round(wAvg(y1, y2, i, points - i)),
				color
			);
	}
}

void toggleDisplay(bool on) {

}

// uses OSD characters to draw the pitch lines
void pitchLine(int yLevel, int width) {
	int osdY = yLevel / 16;
	char osdChar = (yLevel % 16) + 1;
	for (int x = 39 - width; x <= 40 + width; x++) {
		osd.wr_char(x, osdY, osdChar, false);
	}
}

int main() {
	float pitch = 0;
	float roll = 0;
	float slope = 0;
	int intercept = 0;
	bool inverted = false;
	bool renderArrow = true; // adds about 7 ms to frame time :(
	bool bypassFrame = false; // TODO implement these
	bool bypassOsd = false;
	bool bypassGhost = true;


	// Keyboard setup
	int id;
	char key;
	uart.disp("\n\rPS2 device (1-keyboard / 2-mouse): ");
	id = ps2.init();
	uart.disp(id);
	uart.disp("\n\r");

	// @
	long last = 0;

	const float diamDivPi = BALL_RADIUS * 2 / 3.1416;

	const int halfHeight = SCREEN_HEIGHT / 2;
	const int halfWidth = SCREEN_WIDTH / 2;


//    test_start(&led);
    // bypass all cores
    frame.bypass(0);
    bar.bypass(1);
    horizon.bypass(0);
//    gray.bypass(1);
//    ghost.bypass(1);
    osd.bypass(0);
    mouse.bypass(0);
//    sleep_ms(5000);


	frame.clr_screen(REPLACE);

//	for (int i = 0; i < 64; i++) {
//		frame.clr_screen(i);
//		uart.disp(i);
//		uart.disp("\n\r");
//		sleep_ms(500);
//	}

	// draw base (leave circle in middle)
	// gray 01: 0x049
	// gray 02: 0x092
	// gray 03: 0x0DB
	for (int x = 0; x < SCREEN_WIDTH; x++) {
		for (int y = 0; y < SCREEN_HEIGHT; y++) {
			int distance = (x - halfWidth)*(x - halfWidth) + (y - halfHeight)*(y - halfHeight);
			if (distance > BALL_RADIUS * BALL_RADIUS) {
				if (distance < (BALL_RADIUS + BORDER)*(BALL_RADIUS + BORDER)) {
					frame.wr_pix(x, y, 480 - x > y || (x < 210 || y < 130) ? 0x049 : 0x0DB);
				} else {
					frame.wr_pix(x, y, 0x092);
				}
			}
		}
	}

	// draw edges
	for (int x = 0; x < BORDER; x++) {
		// light gray (top & left)
		frame.plot_line(x, 0, x, SCREEN_HEIGHT - x, 0x0DB);
		frame.plot_line(0, x, SCREEN_WIDTH - x, x, 0x0DB);
		// dark gray (bottom & right)
		frame.plot_line(x, SCREEN_HEIGHT - x, SCREEN_WIDTH, SCREEN_HEIGHT - x, 0x049);
		frame.plot_line(SCREEN_WIDTH - x, x, SCREEN_WIDTH - x, SCREEN_HEIGHT, 0x049);
	}

	// roll markings indicators
	float rads;
	for (int roll = 10; roll < 61; roll += 10) {
		if (round(roll) == 40 || round(roll) == 55) {
			roll += 5;
		}
		rads = (roll + 91) * 3.1416 / 180;
		int x1 = cos(rads) * BALL_RADIUS;
		int x2 = cos(rads) * (BALL_RADIUS + (BORDER * (roll < 30 ? 0.5 : 1)));
		int y1 = sin(rads) * BALL_RADIUS;
		int y2 = sin(rads) * (BALL_RADIUS + (BORDER * (roll < 30 ? 0.5 : 1)));
		lazyLine(halfWidth + x1, halfHeight - y1, halfWidth + x2, halfHeight - y2, BORDER, WHITE);
		lazyLine(halfWidth - x1, halfHeight - y1, halfWidth - x2, halfHeight - y2, BORDER, WHITE);
	}
	// roll arrow (at roll = 0)
	for (int y = 0; y < BORDER/2; y++) {
		lazyLine(halfWidth - y / 2, halfHeight - BALL_RADIUS - y, halfWidth + y / 2, halfHeight - BALL_RADIUS - y, 2 * y, WHITE);
	}

	// draw in-ball UI markers
	for (int y = halfHeight; y <= halfHeight + 1; y++) {
		int x1 = BALL_RADIUS - BORDER;
		int x2 = BORDER;
		lazyLine(halfWidth - x1, y, halfWidth - x2, y, BALL_RADIUS - BORDER * 2, YELLOW);
		lazyLine(halfWidth + x1 - 1, y, halfWidth + x2 - 1, y, BALL_RADIUS - BORDER * 2, YELLOW);
		lazyLine(halfWidth - 1, y, halfWidth + 1, y, 3, YELLOW);
	}

	osd.set_color(GREEN, BLACK);

	osd.wr_char(67, 14, 'P');
	osd.wr_char(68, 14, 'I');
	osd.wr_char(69, 14, 'T');
	osd.wr_char(70, 14, 'C');
	osd.wr_char(71, 14, 'H');

	osd.wr_char(38, 3, 'R');
	osd.wr_char(39, 3, 'O');
	osd.wr_char(40, 3, 'L');
	osd.wr_char(41, 3, 'L');

	// ROLL box
	for (int y = 40; y < 85; y++) {
		frame.plot_line(290, y, 350, y, BLACK);
	}
	// PITCH box
	for (int y = 215; y < 265; y++) {
		frame.plot_line(523, y, 590, y, BLACK);
	}
	// ARROW box
	for (int y = 120; y < 170; y++) {
		frame.plot_line(523, y, 590, y, BLACK);
	}
	// FRAME TIME box
	for (int y = 310; y < 360; y++) {
		frame.plot_line(523, y, 590, y, BLACK);
	}
	// INVERT box
	for (int y = 120; y < 170; y++) {
		frame.plot_line(135, y, 68, y, BLACK);
	}
	// SINK RATE box
	for (int y = 215; y < 265; y++) {
		frame.plot_line(135, y, 68, y, BLACK);
	}
	// BANK ANGLE box
	for (int y = 310; y < 360; y++) {
		frame.plot_line(135, y, 68, y, BLACK);
	}
	// INPUT box
	for (int y = 410; y < 440; y++) {
		frame.plot_line(68, y, (640 - 68), y, BLACK);
	}
	// PITCH slider
	for (int y = 110; y <= 370; y++) {
		frame.plot_line(475, y, 510, y, 0xDB);
		if (y >= 120 && y <= 360) {
			if (y % 20 == 0) {
				if (y % 60 == 0) {
					frame.plot_line(480, y, 505, y, 0x092);
				} else {
					frame.plot_line(485, y, 500, y, 0x092);
				}
			}
			frame.wr_pix(492, y, 0x49);
			frame.wr_pix(493, y, 0x49);
		}
	}

	// input bar:
	// CTRLS: [I] Invert | [O] OSD | [F] FULL | [A] Arrow
	osd.wr_char(12, 26, 'C');
	osd.wr_char(13, 26, 'T');
	osd.wr_char(14, 26, 'R');
	osd.wr_char(15, 26, 'L');
	osd.wr_char(16, 26, 'S');
	osd.wr_char(17, 26, ':');

	// [I] Invert
	osd.wr_char(19, 26, '[');
	osd.wr_char(20, 26, 'I');
	osd.wr_char(21, 26, ']');
	osd.wr_char(23, 26, 'I');
	osd.wr_char(24, 26, 'n');
	osd.wr_char(25, 26, 'v');
	osd.wr_char(26, 26, 'e');
	osd.wr_char(27, 26, 'r');
	osd.wr_char(28, 26, 't');

	// | [O] OSD
	osd.wr_char(30, 26, '|');
	osd.wr_char(32, 26, '[');
	osd.wr_char(33, 26, 'O');
	osd.wr_char(34, 26, ']');
	osd.wr_char(36, 26, 'O');
	osd.wr_char(37, 26, 'S');
	osd.wr_char(38, 26, 'D');

	// | [F] Fullscreen
	osd.wr_char(40, 26, '|');
	osd.wr_char(42, 26, '[');
	osd.wr_char(43, 26, 'F');
	osd.wr_char(44, 26, ']');
	osd.wr_char(46, 26, 'F');
	osd.wr_char(47, 26, 'u');
	osd.wr_char(48, 26, 'l');
	osd.wr_char(49, 26, 'l');
	osd.wr_char(50, 26, 's');
	osd.wr_char(51, 26, 'c');
	osd.wr_char(52, 26, 'r');
	osd.wr_char(53, 26, 'e');
	osd.wr_char(54, 26, 'e');
	osd.wr_char(55, 26, 'n');

	// | [A] Arrow
	osd.wr_char(57, 26, '|');
	osd.wr_char(59, 26, '[');
	osd.wr_char(60, 26, 'A');
	osd.wr_char(61, 26, ']');
	osd.wr_char(63, 26, 'A');
	osd.wr_char(64, 26, 'r');
	osd.wr_char(65, 26, 'r');
	osd.wr_char(66, 26, 'o');
	osd.wr_char(67, 26, 'w');

	// frame time display:
	osd.wr_char(67, 20, 'R');
	osd.wr_char(68, 20, 'E');
	osd.wr_char(69, 20, 'N');
	osd.wr_char(70, 20, 'D');
	osd.wr_char(71, 20, 'E');
	osd.wr_char(72, 20, 'R');
	osd.wr_char(69, 21, ' ');
	osd.wr_char(70, 21, 'm');
	osd.wr_char(71, 21, 's');

    // used to draw the roll arrow    (X1, Y1)
	int arrowX1 = 0, arrowY1 = 0; //             /\.
	int arrowX2 = 0, arrowY2 = 0; //            /  \.
	int arrowX3 = 0, arrowY3 = 0; //  (X2, Y2) /____\ (X3, Y3)
	float mid = 3.1416 / 2.0;
	float left = mid * 1.04;
	float right = mid * 0.96;

    while (1) {
    	last = now_ms();

    	// checks for keyboard input
    	if (ps2.get_kb_ch(&key)) {
    		switch (key) {
    		case 'i':
    			inverted = !inverted;
    			break;
    		case 'o':
    			bypassOsd = !bypassOsd;
    			osd.bypass(bypassOsd ? 1 : 0);
    			break;
    		case 'f':
    			bypassFrame = !bypassFrame;
    			frame.bypass(bypassFrame ? 1 : 0);
    			mouse.bypass(bypassFrame ? 1 : 0);
    			break;
    		case 'a':
    			renderArrow = !renderArrow;
            	lazyLine(arrowX1, arrowY1, arrowX2, arrowY2, 9, REPLACE);
            	lazyLine(arrowX1, arrowY1, arrowX3, arrowY3, 9, REPLACE);
            	// arrow warning
				if (!renderArrow) {
					osd.wr_char(67, 8, 'A');
					osd.wr_char(68, 8, 'R');
					osd.wr_char(69, 8, 'R');
					osd.wr_char(70, 8, 'O');
					osd.wr_char(71, 8, 'W');
					osd.wr_char(68, 9, 'O');
					osd.wr_char(69, 9, 'F');
					osd.wr_char(70, 9, 'F');
				} else {
					for (int x = 67; x <= 71; x++) {
						osd.wr_char(x, 8, ' ');
						osd.wr_char(x, 9, ' ');
					}
				}
    			break;
    		case 'g':
//    			bypassGhost = !bypassGhost;
//				ghost.bypass(bypassGhost ? 1 : 0);
				break;
    		}
    		uart.disp(key);
    		uart.disp("\n\r");
    	}

    	accel.update();
    	pitch = (inverted ? -1 : 1) * accel.getPitch(); // pitch in radians
    	roll = (inverted ? -1 : 1) * accel.getRoll(); // roll in radians

    	if (renderArrow) {
        	lazyLine(arrowX1, arrowY1, arrowX2, arrowY2, 9, REPLACE);
        	lazyLine(arrowX1, arrowY1, arrowX3, arrowY3, 9, REPLACE);
        	arrowX1 = cos(roll - mid) * BALL_RADIUS * 0.98 + halfWidth;
        	arrowY1 = sin(roll - mid) * BALL_RADIUS * 0.98 + halfHeight;
        	arrowX2 = cos(roll - left) * BALL_RADIUS * 0.9 + halfWidth;
        	arrowY2 = sin(roll - left) * BALL_RADIUS * 0.9 + halfHeight;
        	lazyLine(arrowX1, arrowY1, arrowX2, arrowY2, 9, WHITE);
        	arrowX3 = cos(roll - right) * BALL_RADIUS * 0.9 + halfWidth;
        	arrowY3 = sin(roll - right) * BALL_RADIUS * 0.9  + halfHeight;
        	lazyLine(arrowX1, arrowY1, arrowX3, arrowY3, 9, WHITE);
    	}

    	slope = tan(roll);
    	intercept = halfHeight + pitch * diamDivPi;
    	horizon.set_slope(slope);
    	horizon.set_intercept(intercept);

    	pitch *= 180 / 3.1416; // pitch & roll is in degrees from this point on
    	roll *= 180 / 3.1416;

    	mouse.move_xy(477, halfHeight - round(pitch * 1.333) - 2);
//    	ghost.move_xy(roll + halfWidth, pitch + halfHeight);

    	/* * * * * OSD DISPLAYS * * * * */

    	// pitch
    	osd.set_color(GREEN, BLACK);
    	short digit1 = (int)abs(pitch) % 10;
    	short digit10 = (int)abs(pitch / 10) % 10;
    	osd.wr_char(69, 15, digit10 != 0 ? digit10 + '0' : ' ');
    	osd.wr_char(70, 15, digit1 + '0');
    	if (pitch < 0) {
    		if (digit10 == 0) {
    			osd.wr_char(68, 15, ' ');
    			osd.wr_char(69, 15, '-');
    		} else {
    			osd.wr_char(68, 15, '-');
    		}
    	} else {
    		osd.wr_char(68, 15, ' ');
    	}

    	// roll
    	digit1 = (int)abs(roll) % 10;
    	digit10 = (int)abs(roll / 10) % 10;
    	osd.wr_char(40, 4, digit1 + '0');
    	osd.wr_char(39, 4, digit10 != 0 ? digit10 + '0' : ' ');
    	if (roll < 0) {
    		if (digit10 == 0) {
    			osd.wr_char(38, 4, ' ');
    			osd.wr_char(39, 4, '-');
    		} else {
    			osd.wr_char(38, 4, '-');
    		}
    	} else {
    		osd.wr_char(38, 4, ' ');
    	}

    	// invert warning
    	if (inverted) {
        	osd.wr_char(10, 8, 'I');
        	osd.wr_char(11, 8, 'N');
        	osd.wr_char(12, 8, 'V');
        	osd.wr_char(13, 8, 'R');
        	osd.wr_char(14, 8, 'T');
        	osd.wr_char(10, 9, 'C');
        	osd.wr_char(11, 9, 'T');
        	osd.wr_char(12, 9, 'R');
        	osd.wr_char(13, 9, 'L');
        	osd.wr_char(14, 9, 'S');
    	} else {
    		for (int x = 10; x <= 14; x++) {
    			osd.wr_char(x, 8, ' ');
    			osd.wr_char(x, 9, ' ');
    		}
    	}

    	// sink rate warning
    	if (pitch < -SINK_THRESHOLD) {
        	osd.wr_char(10, 14, 'S');
        	osd.wr_char(11, 14, 'I');
        	osd.wr_char(12, 14, 'N');
        	osd.wr_char(13, 14, 'K');
        	osd.wr_char(10, 15, 'R');
        	osd.wr_char(11, 15, 'A');
        	osd.wr_char(12, 15, 'T');
        	osd.wr_char(13, 15, 'E');
    	} else {
    		for (int x = 10; x <= 13; x++) {
    			osd.wr_char(x, 14, ' ');
    			osd.wr_char(x, 15, ' ');
    		}
    	}

    	// bank angle warning
    	if (abs(roll) > BANK_THRESHOLD) {
			osd.wr_char(10, 20, 'B');
			osd.wr_char(11, 20, 'A');
			osd.wr_char(12, 20, 'N');
			osd.wr_char(13, 20, 'K');
			osd.wr_char(10, 21, 'A');
			osd.wr_char(11, 21, 'N');
			osd.wr_char(12, 21, 'G');
			osd.wr_char(13, 21, 'L');
			osd.wr_char(14, 21, 'E');
		} else {
			for (int x = 10; x <= 14; x++) {
				osd.wr_char(x, 20, ' ');
				osd.wr_char(x, 21, ' ');
			}
		}

    	// clears OSD pitch lines that were displayed before
    	for (int y = 5; y < 22; y++) {
    		for (int x = 37; x <= 42; x++) {
        		osd.wr_char(x, y, ' ');
    		}
    	}
    	for (int p = -90; p <= 90; p += 15) {
    		int yLevel = halfHeight + (pitch + p) * (BALL_RADIUS / 90.0);
    		if (yLevel > halfHeight - (BALL_RADIUS - BORDER / 2) && yLevel < halfHeight + (BALL_RADIUS - BORDER / 2)) {
    			if (p % 90 == 0) {
        			pitchLine(yLevel, 2);
    			} else if (p % 45 == 0) {
    				pitchLine(yLevel, 1);
    			} else {
    				pitchLine(yLevel, 0);
    			}
    		}
    	}
    	last = now_ms() - last;
		// update render time display
		if (last >= 10) {
			osd.wr_char(67, 21, (last / 10) + '0');
		} else {
			osd.wr_char(67, 21, ' ');
		}
		osd.wr_char(68, 21, (last % 10) + '0');

//        uart.disp("\n\rFrame time (ms): ");
//        uart.disp((int)last);
    } // while
} //main

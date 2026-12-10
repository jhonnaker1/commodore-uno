#ifndef INPUT_H
#define INPUT_H

#define IN_UP 0x01
#define IN_DOWN 0x02
#define IN_LEFT 0x04
#define IN_RIGHT 0x08
#define IN_FIRE 0x10

#define IN_NONE 0xFF

/* No continuous "currently held" source: keys arrive as discrete
   presses. Kept so the interface matches every port. */
unsigned char joy_state(void);
/* Edge-triggered: the key taken from the queue this frame. */
unsigned char joy_pressed(void);
/* The hand slot the same key chose directly ('1'-'9', '0', 'A'-'J'),
   or IN_NONE. Only valid right after the joy_pressed() call that set it. */
unsigned char joy_quick_select(void);

#endif

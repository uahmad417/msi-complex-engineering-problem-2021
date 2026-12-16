#include <avr/io.h> 
#include <inttypes.h>
#include <stdlib.h>
#define F_CPU 16000000UL
#include <util/delay.h>
#include <avr/interrupt.h>

///////*************************PORT DEFINATIONS*************************///////

#define RS PB0						//R/S pin is connected to PORTB Pin 0
#define RW PB1						//R/W pin is connected to PORTB Pin 1
#define EN PB3						//En pin is connected to PORTB Pin 1
#define Emitter PD5					//Emitter connected to PORTD.1
#define LED PD4						//LED connected to PORTD.4
#define Buzzer PD1					//Buzzer connected to PORTD.1
#define Turn_Table_Clockwise PD6
#define Turn_Table_AntiClockwise PD7
#define PAUSE PD3					//Pause button connected to PORTD.3
#define RESET PD2					//Reset button connected to PORTD.2
#define START PB2					//START button connected to PORTB.2

///////*****************************************************************///////

///////****************************FUNTION PROTOTYPES****************************///////

int LCD_init(void);						//This Function initializes the LCD
void LCD_Send_Command(unsigned char);	//This Function sends commands to the LCD
void LCD_Send_Data(unsigned char);		//This Function displays data on the LCD
int LCD_Send_Array(char * ptr);			//This array will be sent to LCD
void Timer1_init(void);					//This Function Configures Timer 1
void Ext_inter_init(void);				//This Function configures the external interrupts for Start, Pause and Reset buttons
void TurnTable_init(void);				//This Function rotates the turntable either clockwise or anticlockwise 
unsigned char read_keypad(void);		//This Function reads the input of the keypad

///////*****************************************************************///////

///////*************************GLOBAL VARIABLES*************************///////

unsigned char keypad[4][4]	={	'/' , 9 , 8 , 7 ,			//This Matrix Includes the keypad entries
								'x' , 6 , 5 , 4 ,
								'-' , 3 , 2 , 1 ,
								'+' ,'=', 0,  'C' };
char counter;												//This variable stores the value which is displayed on LCD
char a,b,c,i;
char buffer[20];
char flag_Pause;											//This Flag Checks for Pause Status
unsigned char rowloc,colloc;

///////******************************************************************///////


//////*********************Program Starts Here**************************///////

int main(void)
{
	DDRD = (1<<Turn_Table_Clockwise)|(1<<Turn_Table_AntiClockwise)|(1<<LED)|(1<<Emitter)|(1<<Buzzer);
	Ext_inter_init();
	sei();
	LCD_init();
	LCD_Send_Array("Enter Time");
	read_keypad();
	flag_Pause = 0;
	while (1)
	{	
		
			
	}
	return(0);
}

int LCD_init()
{
	DDRA = 0xFF;
	DDRB = 0X1B;
	UCSRB&=~(1<<TXEN);				// Disable TXD and RXD of the USART
	UCSRB&=~(1<<RXEN);
	_delay_ms(100);
	PORTB |= (1<<EN);				// Keep EN high at idle state
	LCD_Send_Command(0x38);			// Select LCD mode to 8-bit interface, 2line, and character size to 5x7
	_delay_ms(2);
	LCD_Send_Command(0X0E);			// Turn Display ON, turn ON the cursor, No blinking
	_delay_ms(2);
	LCD_Send_Command(0X01);			// Clear Display
	_delay_ms(2);
	LCD_Send_Command(0X06);			// Increment Cursor, No display shift
	_delay_ms(2);
	return(0);
}
	
void LCD_Send_Command(unsigned char comm)
{
	PORTB &= ~(1<<RS);			// Set RS low for command
	PORTB &= ~(1<<RW);			// Set RW low for writing
	PORTA = comm;				// Send comm on port
	PORTB &= ~(1<<EN);			// Send a short pulse on EN
	_delay_ms(10);
	PORTB |= (1<<EN);
}

void LCD_Send_Data(unsigned char data)
{
	PORTB |= 1<<RS;				// Set RS high for data
	PORTB |= ~(1<<RW);			// Set RW low for writing
	PORTA = data;				// Send data on port
	PORTB &= ~(1<<EN);			// Send a short pulse on EN
	_delay_ms(1);
	PORTB |= (1<<EN);
}

int LCD_Send_Array(char * ptr)
{
	while(*ptr != '\0')
	{
		LCD_Send_Data(*ptr);
		ptr++;
	}
}

void TurnTable_init()
{
	if ((PIND&(1<<0))==0)			//Clockwise rotation
	{
	PORTD &= ~(1<<Turn_Table_AntiClockwise);//PORTD |= (1<<Turn_Table_Clockwise)|(1<<LED)|(1<<Emitter);
	PORTD |= 1<<Turn_Table_Clockwise;
	}
	else							//Anticlockwise Rotation
	{
		PORTD &= ~(1<<Turn_Table_Clockwise);//(1<<Turn_Table_AntiClockwise)|(1<<LED)|(1<<Emitter);
		PORTD|= 1<<Turn_Table_AntiClockwise;
	}
}

void Timer1_init()
{
	OCR1A = 31250;					//Timer Configured for 1sec Delay
	TCCR1A = 0;
	TCCR1B = 0x0C;					//CTC mode, Prescaler 256
	TIMSK = (1<<OCIE1A);			//Enable Timer 1 output compare interrupt		
	return;
}

void Ext_inter_init()
{
	MCUCR = 0x0F;							//INT0 and INT1 configured for Rising Edge
	MCUCSR = 0x40;							//INT2 configured for Rising Edge
	PORTD = (1<<RESET)|(1<<PAUSE);			//pull up activated PD2 PD3
	PORTB |= (1<<START);					//pull up activated PB2
	GICR = (1<<INT0)|(1<<INT1)|(1<<INT2);	//Enable external Interrupts
	return;
}	

unsigned char read_keypad()
{
	counter = 0;
	DDRC = 0xf0;						//Rows output columns input
	PORTC = 0x0f;						// columns are pulled up //0 grounds the rows //f provides vcc to columns
	for (i=3 ; i>0 ; i--)
	{
		PORTC = 0x0f;
		do
		{
			colloc = PINC & 0x0F;
		} while (colloc!=0x0F);			//Control breaks from the loop when key debounces
		do
		{
			_delay_ms(20);
			colloc = (PINC & 0x0F);
		}while(colloc == 0x0F);			//Control breaks from the loop when a key is pressed

		while(1)						//This loop checks row for key pressed
		{
			PORTC = 0xEF;				//ground row 0
			colloc = PINC & 0x0F;
			if(colloc!=0x0F)
			{
				rowloc=0;
				break;
			}
			PORTC = 0xDF;				//ground row 1
			colloc = PINC & 0x0F;
			if(colloc!=0x0F)
			{
				rowloc = 1;
				break;
			}
			PORTC = 0xBF;				//ground row 2
			colloc = PINC & 0x0F;
			if(colloc!=0x0F)
			{
				rowloc = 2;
				break;
			}
			PORTC = 0x7F;				//ground row 3
			colloc = PINC & 0x0F;
			if(colloc!=0x0F)
			{
				rowloc = 3;
				break;
			}
		}
		if(i==3)
		{
			//check column for key pressed
			if (colloc == 0x0E && rowloc==3)
			{
				counter = counter + 30;
				i=4;
			}
			else if(colloc == 0x0E && rowloc!=3)		
			a = (keypad[rowloc][0]);
			else if (colloc==0x0D )
			a = (keypad[rowloc][1]);
			else if (colloc==0x0B)
			a = (keypad[rowloc][2]);
			else if (colloc==0x07)
			a = (keypad[rowloc][3]);
		}
		else if(i==2)
		{
			//check column for key pressed
			if (colloc == 0x0E && rowloc==3)
			{
				counter = counter + 30;
				i=4;
			}
			else if(colloc == 0x0E)		
			b = (keypad[rowloc][0]);
			else if (colloc==0x0D)
			b = (keypad[rowloc][1]);
			else if (colloc==0x0B)
			b = (keypad[rowloc][2]);
			else if (colloc==0x07)
			b = (keypad[rowloc][3]);
		}
		else if (i==1)
		{
			//check column for key pressed
			if (colloc == 0x0E && rowloc==3)
			{
				counter = counter + 30;
				i=4;
			}
			else if(colloc == 0x0E)		
			c = (keypad[rowloc][0]);
			else if (colloc==0x0D)
			c = (keypad[rowloc][1]);
			else if (colloc==0x0B)
			c = (keypad[rowloc][2]);
			else if (colloc==0x07)
			c = (keypad[rowloc][3]);
		}
		if (i==3 && (colloc != 0x0E) )						//For single input
		counter =  a;
		else if(i==2 && (colloc != 0x0E ) )
		counter = a*10 + b;				//For two inputs
		else if (i==1 && (colloc != 0x0E) )
		counter = a*100 + b*10 + c;		//For three inputs
		// Generate sound when key is pressed
		PORTD |= 1<<Buzzer;
		_delay_ms(20);
		PORTD &= ~(1<<Buzzer);
		//To Display Value entered by user
		LCD_Send_Command(0x01);					//Clear LCD Display
		itoa(counter,buffer,10);
		LCD_Send_Array(buffer);
	}
	return 0;
}

///////*************************Interrupt Service Routines*************************///////

//This Routine is serviced after 1 sec	
ISR (TIMER1_COMPA_vect)						
{
	TurnTable_init();
	LCD_Send_Command(0x01);					//Clear LCD Display
	itoa(counter,buffer,10);
	LCD_Send_Array(buffer);
	counter--;
	if (counter==255)
	{
		TCCR1B = 0;
		LCD_Send_Command(0x01);
		LCD_Send_Array("DINNER's READY");
		PORTD = (1<<Buzzer);
		_delay_ms(300);
		PORTD = 0;
		_delay_ms(250);
		PORTD = (1<<Buzzer);
		_delay_ms(300);
		PORTD = 0;
		_delay_ms(250);
		PORTD = (1<<Buzzer);
		_delay_ms(300);
		PORTD = 0;
				
	}
}

//This Routine is serviced when RESET button is pressed
ISR (INT0_vect)									
{
	if (counter!=0)
	{
		TCCR1B = 0;
	counter=0;
	LCD_Send_Command(0x01);
	LCD_Send_Array("DINNER's READY");
	PORTD = (1<<Buzzer);
	_delay_ms(300);
	PORTD = 0;
	_delay_ms(250);
	PORTD = (1<<Buzzer);
	_delay_ms(300);
	PORTD = 0;
	_delay_ms(250);
	PORTD = (1<<Buzzer);
	_delay_ms(300);
	PORTD = 0;
	}
	
}

//This Routine is serviced when PAUSE button is pressed
ISR (INT1_vect)								
{
	// Generate sound when key is pressed
	PORTD |= 1<<Buzzer;
	_delay_ms(20);
	PORTD &= ~(1<<Buzzer);
	if (counter!=0)
	{
		flag_Pause = flag_Pause^1;				//flag to check pause status
		if (flag_Pause==1)
		{
			TCCR1B = 0;
			PORTD = (1<<LED);
		}
		else
		{
			TCCR1B = 0x0C;
			PORTD |= 1<<Emitter;
		}
	}
}

//This Routine is serviced when START button is pressed
ISR (INT2_vect)							
{
	// Generate sound when key is pressed
	PORTD |= 1<<Buzzer;
	_delay_ms(20);
	PORTD &= ~(1<<Buzzer);
	if (counter!=0)
	{	
		Timer1_init();
		TurnTable_init();
		PORTD |= (1<<LED)|(1<<Emitter);
	}
}
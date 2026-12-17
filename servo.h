#ifndef SERVO_H
#define	SERVO_H

/* COMPROBACION DE MODO DEFUNCIONAMIENTO */
#if !defined(SERVO_DIRECT_POSITION) && !defined(SERVO_INDIRECT_POSITION)
#define SERVO_INDIRECT_POSITION
#endif

/* COMPROBACION DE SERVOS DECLARADOS */
#ifndef NUM_SERVOS
#error "Hay que declarar NUM_SERVOS (de 1 a 4) antes de incluir servo.c"
#endif

#if (NUM_SERVOS < 1) || (NUM_SERVOS > 4)
#error "NUM_SERVOS tiene que estar entre 1 y 4"
#endif

#if !defined(SERVO1_PIN)
#error "No se ha declarado el servo 1 (SERVO1_PIN)"
#endif

#if (NUM_SERVOS >= 2) && !defined(SERVO2_PIN)
#error "No se ha declarado el servo 2 (SERVO2_PIN)"
#endif

#if (NUM_SERVOS >= 3) && !defined(SERVO3_PIN)
#error "No se ha declarado el servo 3 (SERVO3_PIN)"
#endif

#if (NUM_SERVOS >= 4) && !defined(SERVO4_PIN)
#error "No se ha declarado el servo 4 (SERVO4_PIN)"
#endif

//un pin declarado de mas leeria un servo que no existe en el array
#if (NUM_SERVOS < 2) && defined(SERVO2_PIN)
#error "SERVO2_PIN declarado pero NUM_SERVOS es menor que 2"
#endif

#if (NUM_SERVOS < 3) && defined(SERVO3_PIN)
#error "SERVO3_PIN declarado pero NUM_SERVOS es menor que 3"
#endif

#if (NUM_SERVOS < 4) && defined(SERVO4_PIN)
#error "SERVO4_PIN declarado pero NUM_SERVOS es menor que 4"
#endif

/* --- CONSTANTES --- */
//genericas
#ifndef TRUE
#define TRUE				1
#endif

#ifndef FALSE
#define FALSE				0
#endif

#define MAX_SERVOS			4	//cuantos servos podemos manejar


//velocidades
#define SERVO_NUM_VEL		8

#define SERVO_VEL1			1
#define SERVO_VEL2			2
#define SERVO_VEL3			3
#define SERVO_VEL4			4
#define SERVO_VEL5			5
#define SERVO_VEL6			10
#define SERVO_VEL7			50
#define SERVO_VEL8			100

#ifndef SERVO_VEL_DEFAULT
#define SERVO_VEL_DEFAULT	(SERVO_NUM_VEL - 1)
#endif

#define S_MIN	0
#define S_MAX	1

//posiciones
#define SERVO_PERIOD		20000	//en uS

#ifndef SERVO_POS_MIN
#define SERVO_POS_MIN		500		//posicion minima del servo
#endif

#ifndef SERVO_POS_MAX
#define SERVO_POS_MAX		2500	//posicion maxima del servo
#endif

#define SERVO_POS_MID		((SERVO_POS_MIN + SERVO_POS_MAX) / 2)

#ifndef SERVO_POS1
#define SERVO_POS1			700		//posicion1 por defecto
#endif

#ifndef SERVO_POS2
#define SERVO_POS2			1700	//posicion2 por defecto
#endif

//Escala de Timer1: con 4, 8, 16 y 32MHz va a 1 tick por uS; con 12, 24 y 48MHz
//(los relojes de los PIC con USB) a 3 ticks por uS. Las posiciones se guardan
//siempre en uS y se pasan a ticks al cargar el CCP.
#if (getenv("CLOCK") == 4000000) || (getenv("CLOCK") == 12000000)
	#define SERVO_T1_DIV	1
#elif (getenv("CLOCK") == 8000000) || (getenv("CLOCK") == 24000000)
	#define SERVO_T1_DIV	2
#elif (getenv("CLOCK") == 16000000) || (getenv("CLOCK") == 48000000)
	#define SERVO_T1_DIV	4
#elif getenv("CLOCK") == 32000000
	#define SERVO_T1_DIV	8
#else
	#ERROR "La velocidad del PIC debe ser de 4, 8, 12, 16, 24, 32 o 48MHz"
#endif

#if (getenv("CLOCK") == 12000000) || (getenv("CLOCK") == 24000000) || (getenv("CLOCK") == 48000000)
	#define SERVO_TICKS_US		3
	#define SERVO_US_A_TICKS(us)	((us) + ((us) << 1))	//x3 sin multiplicar
#else
	#define SERVO_TICKS_US		1
	#define SERVO_US_A_TICKS(us)	(us)
#endif

//Timer1 desborda 65536 - CERO_TIMER1 ticks despues de cargarlo: 5000uS por ranura
#define CERO_TIMER1			(65536 - (SERVO_PERIOD / MAX_SERVOS) * SERVO_TICKS_US)

//Retrasos de las interrupciones, en instrucciones (CCS 5.118):
//- SERVO_INSTR_T1: entre leer Timer1 y volver a escribirlo en TIMER1_isr pasan
//  unas 29 instrucciones en PIC16, y al escribirlo se pierde lo acumulado en el
//  prescaler. Se compensa con el equivalente a 32 instrucciones en ticks.
//- SERVO_INSTR_CCP: el pin sube en TIMER1_isr unas 26 instrucciones despues del
//  desbordamiento y baja en CCP1_isr casi sin retraso: el CCP se retrasa lo mismo
//  para que el pulso dure lo pedido.
//PIC16 medido en placa (16F1825); PIC18 medido en el simulador de MPLAB X
//(18F24K50 a 12, 24 y 48MHz): pulsos de 1000-2500uS con +0/+0,7uS y 20,000mS.
#if getenv("BITS_PER_INSTRUCTION") == 16	//PIC18
	#define SERVO_INSTR_T1		12
	#define SERVO_INSTR_CCP		12
#else
	#define SERVO_INSTR_T1		32
	#define SERVO_INSTR_CCP		26
#endif
#define SERVO_T1_AJUSTE		(SERVO_INSTR_T1 / SERVO_T1_DIV)
#define CERO_CCP			(CERO_TIMER1 + SERVO_INSTR_CCP / SERVO_T1_DIV)

//Calculos ADC/POT -> Posicion servo
#define RANGO_SERVOS		(signed int32)(SERVO_POS_MAX - SERVO_POS_MIN)


#ifndef POT_MAX_VAL
#define POT_MAX_VAL		255
#endif

#define DIV_BY_256(x)	(x>>8)	//macro para dividir un valor entre 256

//energy save
#ifndef ENERGY_SAVE_DEFAULT
#define ENERGY_SAVE_DEFAULT	TRUE
#endif

#ifndef TIEMPO_ENERGY_SAVE
#define TIEMPO_ENERGY_SAVE	1000	//mS que mantiene el servo en posicion despues de haber llegado
#endif								//tiene que ser multiplo de 20, y max 5100mS

#if (TIEMPO_ENERGY_SAVE < 20) || (TIEMPO_ENERGY_SAVE > 5100)
#error "TIEMPO_ENERGY_SAVE tiene que estar entre 20 y 5100 mS"
#endif

#define VUELTAS_ENERGY_SAVE	(1000 * TIEMPO_ENERGY_SAVE / SERVO_PERIOD)
/* ------------------ */

#ifdef SERVO_DIRECT_POSITION
typedef struct{
	long pos;		//posicion actual del servo (2 bytes)
	long min;		//posicion minima del servo (2 bytes)
	long max;		//posicion maxima del servo (2 bytes)
}servo_t;
#else	
typedef struct{
	long pos;		//posicion actual del servo (2 bytes)
	long fin;		//posicion a la que queremos llegar (2 bytes)
	long min;		//posicion minima del servo (2 bytes)
	long max;		//posicion maxima del servo (2 bytes)
	int contES;		//variable para contar el energy save (1 byte)
	
	int enabled:1;	//flag para saber si el servo se esta moviendo (1 bit)
	int ES:1;		//flag para saber si este servo tiene EnergySave activado (1 bit)
	int vel:3;		//velocidad del servo, 8 velocidades (3 bits)
	int stop:1;		//flag para saber si llego al final del movimiento
	int dirPos:1;	//indica si se encuentra de camino a S_MIN o S_MAX
	int nul:1;		//de momento este bit no se usa
}servo_t;
#endif

/* VARIABLES GOBALES */
#ifdef SERVO_INDIRECT_POSITION
const int ServoVel[SERVO_NUM_VEL] = {SERVO_VEL1, SERVO_VEL2, SERVO_VEL3, SERVO_VEL4, SERVO_VEL5, SERVO_VEL6, SERVO_VEL7, SERVO_VEL8};
#endif

short flagServoRefresh = FALSE;	//indica si hay que modificar el pulso de los servos
int ServoFrame = 0;				//variable para saber que servo estamos controlando
servo_t Servo[NUM_SERVOS];		//crea la variable de servos

/* MACROS */
#byte SERVO_TMR1L	= getenv("SFR:TMR1L")

//Acceso a un servo. Con un solo servo el indice es siempre 0 y el compilador
//accede directo a Servo[0]; con varios se usa un puntero, que sale mas corto
//que calcular Servo[num] en cada acceso.
#if NUM_SERVOS == 1
#define SERVO_SEL(n)
#define SV					Servo[0]
#else
#define SERVO_SEL(n)		servo_t *sp = &Servo[n]
#define SV					(*sp)
#endif

//Escribe la posicion (16 bits) sin que TIMER1_isr pueda leerla a medias
#define SERVO_SET_POS(dst, val)	{ disable_interrupts(INT_TIMER1); dst = val; enable_interrupts(INT_TIMER1); }

#ifdef SERVO_INVERT_SIGNAL
#define SERVO_SIGNAL_HIGH(x)	output_low(x)
#define SERVO_SIGNAL_LOW(x)		output_high(x)
#define SERVO_ENABLED(x)		!Servo[x].enabled
#else
#define SERVO_SIGNAL_HIGH(x)	output_high(x)
#define SERVO_SIGNAL_LOW(x)		output_low(x)
#define SERVO_ENABLED(x)		Servo[x].enabled
#endif

/* PROTOTIPOS */
void TIMER1_isr(void);
void CCP1_isr(void);

void Servo_init(void);
void Servo_Mover(int num, long pos);

void Servo_Mover_Pot(int potVal);
void Servo_Mover_Pot(int num, int potVal);

void Servo_Mover_Pot_Small(int potVal);
void Servo_Mover_Pot_Small(int num, int potVal);

#ifdef SERVO_DIRECT_POSITION
void Servo_Config(int num, long min, long max);
#else
void Servo_Config(int num, long min, long max, int vel, short es);
void Servo_Active(int num, short en);
void Servo_Refresh_Pos(void);
#endif

#endif	/* SERVO_H */

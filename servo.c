#include "servo.h"

/*
 * TIMER 1
 * Interrumpe cada 5mS
 * En cada interrupcion se pone en high el pin del servo correspondiente y se
 * actualiza el CCP con el valor de dicho servo.
 * Cuando trabajamos con menos de 4 servos los servos que no se usan no tienen
 * CCP al que actualizar, por lo que se usa un valor cualquiera dentro del rango
 * 
 * Usa 56 de ROM
 */
#int_TIMER1 //timer control de servo
void TIMER1_isr(void) {
//Configurado para 1 tick cada 1 uS
short ServoOutOfRange = FALSE;
	
	//reinicia el timer sumando lo que ya ha contado desde el desbordamiento, asi
	//la latencia de la interrupcion no alarga la ranura
	set_timer1(get_timer1() + (CERO_TIMER1 + SERVO_T1_AJUSTE));
	
	switch(ServoFrame){
		case(0):
#ifdef SERVO1_PIN
	#ifdef SERVO_DIRECT_POSITION
			SERVO_SIGNAL_HIGH(SERVO1_PIN);
	#else
			output_bit(SERVO1_PIN, SERVO_ENABLED(0));
	#endif
#endif
			break;
		case(1):
#ifdef SERVO2_PIN
	#ifdef SERVO_DIRECT_POSITION
			SERVO_SIGNAL_HIGH(SERVO2_PIN);
	#else
			output_bit(SERVO2_PIN, SERVO_ENABLED(1));
	#endif
#else
			ServoOutOfRange = TRUE;
#endif
			break;
		case(2):
#ifdef SERVO3_PIN
	#ifdef SERVO_DIRECT_POSITION
			SERVO_SIGNAL_HIGH(SERVO3_PIN);
	#else
			output_bit(SERVO3_PIN, SERVO_ENABLED(2));
	#endif
#else
			ServoOutOfRange = TRUE;
#endif
			break;
		case(3):
#ifdef SERVO4_PIN
	#ifdef SERVO_DIRECT_POSITION
			SERVO_SIGNAL_HIGH(SERVO4_PIN);
	#else
			output_bit(SERVO4_PIN, SERVO_ENABLED(3));
	#endif
#else
			ServoOutOfRange = TRUE;
#endif
			flagServoRefresh = TRUE;
			break;
	}
	
	if(ServoOutOfRange == FALSE){
		CCP_1 = CERO_TIMER1 + Servo[ServoFrame].pos;   //actualiza el CCP con el valor de posicion actual
	}
	else{
		CCP_1 = CERO_TIMER1 + SERVO_POS_MAX;   //actualiza el CCP con un valor "cualquiera" de servo
	}
}

/*
 * CCP 1
 * Pone en LOW el PWM del servo correspondiente
 * 
 * Usa 22 de ROM
 */
#int_CCP1
void CCP1_isr(void){
	//apaga el servo correspondiente
	switch(ServoFrame){
		case(0):
#ifdef SERVO1_PIN
			SERVO_SIGNAL_LOW(SERVO1_PIN);
#endif
			ServoFrame = 1;
			break;
		case(1):
#ifdef SERVO2_PIN
			SERVO_SIGNAL_LOW(SERVO2_PIN);
#endif
			ServoFrame = 2;
			break;
		case(2):
#ifdef SERVO3_PIN
			SERVO_SIGNAL_LOW(SERVO3_PIN);
#endif
			ServoFrame = 3;
			break;
		case(3):
#ifdef SERVO4_PIN
			SERVO_SIGNAL_LOW(SERVO4_PIN);
#endif
			ServoFrame = 0;
			break;
	}
}

/* RUTINAS */

/*
 * Escribe la posicion de un servo sin que la interrupcion de Timer1 pueda leer
 * el valor a medias (es de 16 bits y la ISR lo usa para cargar el CCP)
 */
void Servo_SetPos(int num, long pos){
short en = interrupt_enabled(INT_TIMER1);

	disable_interrupts(INT_TIMER1);
	Servo[num].pos = pos;
	if(en)
		enable_interrupts(INT_TIMER1);
}

/*
 * Recorta una posicion a los limites del servo. Admite rangos invertidos
 * (min > max), que se usan para que _Pot mueva el servo al reves.
 */
long Servo_Limitar(int num, long pos){
long lo, hi;

	if(Servo[num].min <= Servo[num].max){
		lo = Servo[num].min;
		hi = Servo[num].max;
	}
	else{
		lo = Servo[num].max;
		hi = Servo[num].min;
	}
	if(pos < lo)
		return lo;
	if(pos > hi)
		return hi;
	return pos;
}

/* 
 * Configura el timer1 para que tenga ticks de 1uS
 * Habilita las interrupciones
 * Hay que llamarla despues de Servo_Config() para todos los servos
 * 
 * Usa 33 de ROM
 */ 
void Servo_init(void){
//timer1 config
#if getenv("CLOCK") == 4000000
	setup_timer_1(T1_INTERNAL|T1_DIV_BY_1);		
#elif getenv("CLOCK") == 8000000
	setup_timer_1(T1_INTERNAL|T1_DIV_BY_2);
#elif getenv("CLOCK") == 16000000
	setup_timer_1(T1_INTERNAL|T1_DIV_BY_4);
#elif getenv("CLOCK") == 32000000
	setup_timer_1(T1_INTERNAL|T1_DIV_BY_8);
#else
	#ERROR La velocidad del PIC debe ser de 4, 8, 16 o 32Mhz
#endif
	
	//La primera trama empieza con el desbordamiento de Timer1 (servo 0). El CCP
	//se carga ya en la escala del timer para que no salte antes de tiempo.
	ServoFrame = 0;
	CCP_1 = CERO_TIMER1 + Servo[0].pos;
	set_timer1(0xFFF0);				//desborda enseguida
	setup_ccp1(CCP_COMPARE_INT);	//configura CCP
	clear_interrupt(INT_CCP1);
	clear_interrupt(INT_TIMER1);
	
	enable_interrupts(INT_TIMER1);	//activa timer 1
	enable_interrupts(INT_CCP1);	//activa CCP1
	enable_interrupts(GLOBAL);		//enable global interrupt
}

/*
 * Configura el servo
 * -num: numero del servo que estamos configurando (entre 0 y NUM_SERVOS-1)
 * -min: valor minimo para el servo (en uS) tambien llamado POSICION1
 * -max: valor maximo para el servo (en uS)	tambien llamado POSICION2
 * -vel: velocidad a la que se mueve (de 0 a 7) [para SERVO_INDIRECT_POSITION]
 * -es: EnergySave activo o no [para SERVO_INDIRECT_POSITION]
 */
#ifdef SERVO_DIRECT_POSITION
void Servo_Config(int num, long min, long max){
	if(num >= NUM_SERVOS) return;
	//de momento asumimos que el usuario ha configurado el TRIS de cada pin
	Servo_SetPos(num, min);	//establece posicion actual
	Servo[num].min = min;	//establece minimo
	Servo[num].max = max;	//establece maximo
	//Servo[num].enabled = TRUE;
}
#else
void Servo_Config(int num, long min, long max, int vel, short es){
	if(num >= NUM_SERVOS) return;
	//de momento asumimos que el usuario ha configurado el TRIS de cada pin
	Servo[num].vel = vel;	//establece velocidad
	Servo[num].min = min;	//establece minimo
	Servo[num].max = max;	//establece maximo

	Servo_SetPos(num, min);	//establece posicion actual
	Servo[num].fin = min;
	Servo[num].ES = es;
	Servo[num].contES = 0;
	Servo[num].enabled = FALSE;
	Servo[num].stop = TRUE;
	//Servo[num].enabled = TRUE;
}
#endif

#ifdef SERVO_INDIRECT_POSITION
/*
 * ACTIVA O DESACTIVA EL ENVIO DE PULSOS AL SERVO
 *	"num" dice a que servo va dirigido
 *	"en" dice si lo activamos (true) o desactivamos (false)
 */
void Servo_Active(int num, short en){
	if(num >= NUM_SERVOS) return;
	Servo[num].contES = 0;
	Servo[num].enabled = en;
}
#endif

/*
 * POSICIONAMIENTO DE SERVOS
 * "num" dice a que servo va dirigido
 * "pos" dice la posicion del servo a la que queremos ir
 * La posicion se recorta a los limites min y max dados en Servo_Config()
 * 
 * Usa 23 de ROM
 */
void Servo_Mover(int num, long pos){	
	if(num >= NUM_SERVOS) return;
	pos = Servo_Limitar(num, pos);
#ifdef SERVO_DIRECT_POSITION
	Servo_SetPos(num, pos);
#else
	Servo[num].fin = pos;
	Servo[num].contES = 0;
	Servo[num].enabled = TRUE;
	
	Servo[num].stop = FALSE;
	
	if(pos == Servo[num].min){
		Servo[num].dirPos = S_MIN;
	}
	else if(pos == Servo[num].max){
		Servo[num].dirPos = S_MAX;
	}
#endif
}

#ifdef SERVO_INDIRECT_POSITION
/*
 * ACTUALIZA POSICIONES DE SERVOS
 * esta rutina hay que llamarla constantemente desde el main
 * para que actualice los valores de los servos
 * 
 * Usa 
 */
void Servo_Refresh_Pos(void){
int x;
long pos;
	
	if(flagServoRefresh == TRUE){
		flagServoRefresh = FALSE;
		
		//aumenta la posicion en los servos que estan activos
		for(x=0;x<NUM_SERVOS;x++){
			if(Servo[x].enabled == TRUE){
				pos = Servo[x].pos;
				/* estamos incrementando pos */
				if(pos < Servo[x].fin){
					pos = pos + ServoVel[Servo[x].vel];
					//si nos pasamos
					if(pos > Servo[x].fin){
						pos = Servo[x].fin;
					}
					Servo_SetPos(x, pos);
				}
				/* estamos disminuyendo pos */
				else if(pos > Servo[x].fin){
					pos = pos - ServoVel[Servo[x].vel];
					//si nos pasamos (o la resta da la vuelta por debajo de 0)
					if((pos < Servo[x].fin) || (pos > Servo[x].pos)){
						pos = Servo[x].fin;
					}
					Servo_SetPos(x, pos);
				}
				/* hemos llegado al final*/
				else{	//servo[x].pos == servo[x].fin
					Servo[x].stop = TRUE;
					//solo usamos el contador si EnergySave esta activado
					if(Servo[x].ES == TRUE){
						if(++Servo[x].contES == VUELTAS_ENERGY_SAVE){
							Servo[x].enabled = FALSE;
						}
					}
				}
			}
		}
	}
}
#endif

/*
 * Mueve el servo a una posicion acorde al valor de un potenciometro
 * Consume mas ROM pero es mas precisa
 * 
 * Consume 202 de ROM ¿?
 */
void Servo_Mover_Pot(int potVal){
signed int32 tmp;

	tmp = potVal * RANGO_SERVOS;
	tmp = tmp / POT_MAX_VAL;

	Servo_Mover(0, Servo[0].min + tmp);
}

void Servo_Mover_Pot(int num, int potVal){
signed int32 tmp;

	tmp = potVal * RANGO_SERVOS;
	tmp = tmp / POT_MAX_VAL;
	
	Servo_Mover(num, Servo[num].min + tmp);
}

/*
 * Mueve el servo a una posicion acorde al valor de un potenciometro
 * Para usar esta funcion hay que calcular SERVO_POS_MIN y SERVO_POS_MAX
 * de acuerdo con el archivo de Excel adjunto para que los resultados sean
 * mas precisos
 * 
 * Consume 76 de ROM ¿?
 */

void Servo_Mover_Pot_Small(int potVal){
signed int32 tmp;

	tmp = potVal * RANGO_SERVOS;
	tmp = DIV_BY_256(tmp);


	Servo_Mover(0, Servo[0].min + tmp);
}

void Servo_Mover_Pot_Small(int num, int potVal){
signed int32 tmp;

	tmp = potVal * RANGO_SERVOS;
	tmp = DIV_BY_256(tmp);

	Servo_Mover(num, Servo[num].min + tmp);
}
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
//Configurado para 1 tick cada 1 uS (3 ticks por uS a 12, 24 y 48MHz)
	
	//reinicia el timer sumando lo que ya ha contado desde el desbordamiento, asi
	//la latencia de la interrupcion no alarga la ranura. Al entrar aqui el timer
	//lleva pocos ticks (menos de 256), basta con el byte bajo.
	set_timer1((CERO_TIMER1 + SERVO_T1_AJUSTE) + SERVO_TMR1L);
	
	//cada caso carga el CCP con su servo (indice fijo: sin multiplicar dentro
	//de la interrupcion). Las ranuras sin servo usan un valor "cualquiera".
	switch(ServoFrame){
		case(0):
#ifdef SERVO1_PIN
	#ifdef SERVO_DIRECT_POSITION
			SERVO_SIGNAL_HIGH(SERVO1_PIN);
	#else
			output_bit(SERVO1_PIN, SERVO_ENABLED(0));
	#endif
			CCP_1 = CERO_CCP + SERVO_US_A_TICKS(Servo[0].pos);
#else
			CCP_1 = CERO_CCP + SERVO_US_A_TICKS(SERVO_POS_MAX);
#endif
			break;
		case(1):
#ifdef SERVO2_PIN
	#ifdef SERVO_DIRECT_POSITION
			SERVO_SIGNAL_HIGH(SERVO2_PIN);
	#else
			output_bit(SERVO2_PIN, SERVO_ENABLED(1));
	#endif
			CCP_1 = CERO_CCP + SERVO_US_A_TICKS(Servo[1].pos);
#else
			CCP_1 = CERO_CCP + SERVO_US_A_TICKS(SERVO_POS_MAX);
#endif
			break;
		case(2):
#ifdef SERVO3_PIN
	#ifdef SERVO_DIRECT_POSITION
			SERVO_SIGNAL_HIGH(SERVO3_PIN);
	#else
			output_bit(SERVO3_PIN, SERVO_ENABLED(2));
	#endif
			CCP_1 = CERO_CCP + SERVO_US_A_TICKS(Servo[2].pos);
#else
			CCP_1 = CERO_CCP + SERVO_US_A_TICKS(SERVO_POS_MAX);
#endif
			break;
		case(3):
#ifdef SERVO4_PIN
	#ifdef SERVO_DIRECT_POSITION
			SERVO_SIGNAL_HIGH(SERVO4_PIN);
	#else
			output_bit(SERVO4_PIN, SERVO_ENABLED(3));
	#endif
			CCP_1 = CERO_CCP + SERVO_US_A_TICKS(Servo[3].pos);
#else
			CCP_1 = CERO_CCP + SERVO_US_A_TICKS(SERVO_POS_MAX);
#endif
			flagServoRefresh = TRUE;
			break;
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
 * Configura el timer1 para que tenga ticks de 1uS (3 ticks por uS a 12, 24 y 48MHz)
 * Habilita las interrupciones
 * Hay que llamarla despues de Servo_Config() para todos los servos
 * 
 * Usa 33 de ROM
 */ 
void Servo_init(void){
//timer1 config
#if SERVO_T1_DIV == 1
	setup_timer_1(T1_INTERNAL|T1_DIV_BY_1);
#elif SERVO_T1_DIV == 2
	setup_timer_1(T1_INTERNAL|T1_DIV_BY_2);
#elif SERVO_T1_DIV == 4
	setup_timer_1(T1_INTERNAL|T1_DIV_BY_4);
#else
	setup_timer_1(T1_INTERNAL|T1_DIV_BY_8);
#endif
	
	//La primera trama empieza con el desbordamiento de Timer1 (servo 0). El CCP
	//se carga ya en la escala del timer para que no salte antes de tiempo.
	ServoFrame = 0;
	CCP_1 = CERO_CCP + SERVO_US_A_TICKS(Servo[0].pos);
	set_timer1(0xFFF0);				//desborda enseguida
#ifdef CCP_COMPARE_INT
	setup_ccp1(CCP_COMPARE_INT);	//configura CCP (solo interrupcion)
#else
	//CCP de las familias con PPS (16F152xx/153xx/183xx): no hay modo de solo
	//interrupcion. El pulso de salida no llega a ningun pin mientras no se le
	//asigne uno con #pin_select, y este modo no reinicia Timer1.
	setup_ccp1(CCP_COMPARE_PULSE);
#endif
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
	SERVO_SEL(num);
	//de momento asumimos que el usuario ha configurado el TRIS de cada pin
	SERVO_SET_POS(SV.pos, min);	//establece posicion actual
	SV.min = min;	//establece minimo
	SV.max = max;	//establece maximo
}
#else
void Servo_Config(int num, long min, long max, int vel, short es){
	if(num >= NUM_SERVOS) return;
	SERVO_SEL(num);
	//de momento asumimos que el usuario ha configurado el TRIS de cada pin
	SV.vel = vel;	//establece velocidad
	SV.min = min;	//establece minimo
	SV.max = max;	//establece maximo

	SERVO_SET_POS(SV.pos, min);	//establece posicion actual
	SV.fin = min;
	SV.ES = es;
	SV.contES = 0;
	SV.enabled = FALSE;
	SV.stop = TRUE;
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
	SERVO_SEL(num);
	SV.contES = 0;
	SV.enabled = en;
}
#endif

/*
 * POSICIONAMIENTO DE SERVOS
 * "num" dice a que servo va dirigido
 * "pos" dice la posicion del servo a la que queremos ir
 * -Para SERVO_DIRECT_POSITION asumimos que num y el valor que nos pasan estan
 * dentro de los limites del servo (asi la rutina es minima)
 * -Para SERVO_INDIRECT_POSITION la posicion se recorta a los limites min y max
 * dados en Servo_Config() (tambien si min > max)
 */
void Servo_Mover(int num, long pos){
#ifdef SERVO_DIRECT_POSITION
	SERVO_SET_POS(Servo[num].pos, pos);
#else
	long lo, hi;
	
	if(num >= NUM_SERVOS) return;
	SERVO_SEL(num);
	
	lo = SV.min;
	hi = SV.max;
	if(lo > hi){	//rango invertido
		lo = SV.max;
		hi = SV.min;
	}
	if(pos < lo)
		pos = lo;
	else if(pos > hi)
		pos = hi;
	
	SV.fin = pos;
	SV.contES = 0;
	SV.enabled = TRUE;
	
	SV.stop = FALSE;
	
	if(pos == SV.min){
		SV.dirPos = S_MIN;
	}
	else if(pos == SV.max){
		SV.dirPos = S_MAX;
	}
#endif
}

#ifdef SERVO_INDIRECT_POSITION
/*
 * Avanza la posicion de un servo un paso hacia su posicion final.
 * Es el cuerpo comun de Servo_Refresh_Pos(); con un solo servo SV es Servo[0]
 * y el compilador accede directo, sin calcular el indice.
 */
#inline
void Servo_Paso(int num){
long pos;
	SERVO_SEL(num);
	
	if(SV.enabled == TRUE){
		pos = SV.pos;
		/* estamos incrementando pos */
		if(pos < SV.fin){
			pos = pos + ServoVel[SV.vel];
			//si nos pasamos
			if(pos > SV.fin){
				pos = SV.fin;
			}
			SERVO_SET_POS(SV.pos, pos);
		}
		/* estamos disminuyendo pos */
		else if(pos > SV.fin){
			pos = pos - ServoVel[SV.vel];
			//si nos pasamos (o la resta da la vuelta por debajo de 0)
			if((pos < SV.fin) || (pos > SV.pos)){
				pos = SV.fin;
			}
			SERVO_SET_POS(SV.pos, pos);
		}
		/* hemos llegado al final*/
		else{	//pos == fin
			SV.stop = TRUE;
			//solo usamos el contador si EnergySave esta activado
			if(SV.ES == TRUE){
				if(++SV.contES == VUELTAS_ENERGY_SAVE){
					SV.enabled = FALSE;
				}
			}
		}
	}
}

/*
 * ACTUALIZA POSICIONES DE SERVOS
 * esta rutina hay que llamarla constantemente desde el main
 * para que actualice los valores de los servos
 */
void Servo_Refresh_Pos(void){
	if(flagServoRefresh == TRUE){
		flagServoRefresh = FALSE;
#if NUM_SERVOS == 1
		Servo_Paso(0);
#else
		int x;
		for(x=0;x<NUM_SERVOS;x++){
			Servo_Paso(x);
		}
#endif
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
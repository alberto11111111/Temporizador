// Pines del display 7 segmentos(A-G)
#define segA 6
#define segB 7
#define segC 8
#define segD 9
#define segE 10
#define segF 11
#define segG 12
#define segDP 13 // Punto decimal 

// Pines de los digitos(D1-D4)
#define dig1 5
#define dig2 4
#define dig3 3
#define dig4 2

// Pines de entrada
#define pinCLK A4   // Pin CLK del potenciometro
#define pinDT  A5   // Pin DT del potenciometro
#define pinBoton A0 // Pin SW (botón) del potenciometro
#define pinBuzzer A2
#define pinLed A1

//Definimos las variables 
long segundosTotales = 0; //Tiempo total que se mostrara
bool estaCorriendo = false; //Si el tiempo baja se pone a true y si esta pausado se pondra a false
bool fin = false;   //Indica el fin del temporizador

//Variable que usaremos con millis()
unsigned long tiempoAnterior = 0; 

// Tabla para mostrar los numeros del 0 al 9 en el display
const byte numeros[10][7] = {
  {1,1,1,1,1,1,0}, // 0
  {0,1,1,0,0,0,0}, // 1
  {1,1,0,1,1,0,1}, // 2
  {1,1,1,1,0,0,1}, // 3
  {0,1,1,0,0,1,1}, // 4
  {1,0,1,1,0,1,1}, // 5
  {1,0,1,1,1,1,1}, // 6
  {1,1,1,0,0,0,0}, // 7
  {1,1,1,1,1,1,1}, // 8
  {1,1,1,1,0,1,1}  // 9
};

// Pines de los segmentos (A-G)
const int pinesSegmentos[7] = { segA, segB, segC, segD, segE, segF, segG };
// Pines de los dígitos (D1-D4)
const int pinesDigitos[4] = { dig1, dig2, dig3, dig4 };


//Funciones del Display 

//Funcion que enciende los segmentos para un numero
void encenderSegmentos(int num) {
  //Recorremos los 7 segmentos
  for (int i=0; i<7; i++) {
    digitalWrite(pinesSegmentos[i], numeros[num][i]);
  }
  digitalWrite(segDP, LOW); // Punto apagado
}

//Funcion para apagar todos los digitos
void apagarDigitos() {
  for (int i=0; i<4; i++) {
    digitalWrite(pinesDigitos[i], HIGH); //Al ponerlo en HIGH se apaga el digito porque mi display es de catodo comun
  }
}

//Muestra el tiempo total y usa el multiplexado para que los 4 digitos estén encendidos a la vez
void mostrarTiempo(long t) {
  //Ponemos los limites para que el tiempo este encuadrado en los 4 digitos y no supere esa cantidad
  if (t < 0) t = 0;
  if (t > 5999) t = 5999; 

  //Calculamos minutos y segundos
  int minutos = t / 60;
  int segundos = t % 60;
  
  //Separamos el tiempo en 4 digitos
  int digitos[4] = { minutos/10, minutos%10, segundos/10, segundos%10 };

  //Bucle de multiplexado
  for (int i=0; i<4; i++) {
    apagarDigitos(); //Apaga todos los digitos antes de cambiar para que no se mezclen
    encenderSegmentos(digitos[i]);
    digitalWrite(pinesDigitos[i], LOW); // Enciende este dígito
    delayMicroseconds(1200); // Tiempo visible
  }
}

//Funcion para el sonido
void sonidoTick() {
  //Sonido corto para cada vez que pasa un segundo
  tone(pinBuzzer, 2000, 40);
}
void sonidoFin() {
  //Sonido largo para cuando el temporizador llega a cero
  tone(pinBuzzer, 1500, 900);
}

//Lógica del potenciometro
int historialPotenciometro = 0;
//Tabla para leer el potenciometro sin errores
const int8_t tablaPotenciometro[16] = {
  0, -1, +1,  0, +1,  0,  0, -1, -1,  0,  0, +1,  0, +1, -1,  0
};

//Función que lee los pines CLK y DT del potenciometro
int leerPotenciometro() {
  int A = !digitalRead(pinCLK);
  int B = !digitalRead(pinDT);
  return (A << 1) | B;
}

//Función para ajustar el tiempo usando el potenciometro
void ajustarTiempo() {
  //Si el tiempo esta corriendo no se puede ajustar el tiempo
  if (estaCorriendo) return; 

  //Utilizamos la tabla para aplicar el giro del potenciometro que ajusta el tiempo(Hacia la izquierda y hacia la derecha)
  historialPotenciometro = ((historialPotenciometro << 2) | leerPotenciometro()) & 0x0F;
  int cambio = tablaPotenciometro[historialPotenciometro]; 

  //Si hubo un giro sumo o resto segundos
  if (cambio) {
    long t = segundosTotales + cambio;

    //Aplicamos el limite de tiempo
    if (t < 0) t = 0;
    if (t > 5999) t = 5999;

    //Actualizo el tiempo
    segundosTotales = t;
  }
}

//Lógica del Botón
//Variable que guarda el estado anterior del botón
bool botonAnterior = HIGH;
//Variable que mide el tiempo que se mantiene apretado el boton
unsigned long tiempoPulsado = 0;

//Funcion que comprueba si se apreto el boton
void manejarBoton() {
  //Leo el estado actual del boton
  bool estadoActual = digitalRead(pinBoton);

  //Detecta cuando se presiono el boton
  if (botonAnterior == HIGH && estadoActual == LOW) {
    tiempoPulsado = millis();
  }

  //Detecta cuando se solto el boton
  if (botonAnterior == LOW && estadoActual == HIGH) {
    //Calculo el tiempo que estuvo presionado
    unsigned long duracion = millis() - tiempoPulsado;

    //Si la pulsacion es larga (1.2 segundos o mas) se resetea todo a 0
    if (duracion > 1200) {
      segundosTotales = 0;
      estaCorriendo = false;
      fin  = false;
      digitalWrite(pinLed, LOW);
      tiempoAnterior = millis(); // Reinicia el tiempo
    } 
    //Si la pulsacion es corta se inicia o se pausa el temporizador
    else {
      
      if (!estaCorriendo && segundosTotales > 0) {
        estaCorriendo = true; //Empieza la cuenta atras
        tiempoAnterior = millis(); 
      } else {
        estaCorriendo = !estaCorriendo; //Pausa (si ya estaba corriendo) o reanuda(si ya estaba pausado)
        tiempoAnterior = millis(); //Reinicia al reanudar
      }
      fin = false;
    }
  }
  //Guardo el estado actual
  botonAnterior = estadoActual;
}



void setup() {
  // Configuramos los pines de segmentos y digitos como salida(OUTPUT)
  for (int i=0; i<7; i++) pinMode(pinesSegmentos[i], OUTPUT);
  pinMode(segDP, OUTPUT);
  for (int i=0; i<4; i++) pinMode(pinesDigitos[i], OUTPUT);

  // Configuramos los pines de entrada con PULLUP
  pinMode(pinCLK, INPUT_PULLUP);
  pinMode(pinDT, INPUT_PULLUP);
  pinMode(pinBoton, INPUT_PULLUP);
  
  //Pines de salida para buzzer y LED
  pinMode(pinBuzzer, OUTPUT);
  pinMode(pinLed, OUTPUT);

  //Estado inicial
  apagarDigitos();
  digitalWrite(pinLed, LOW);
  
  historialPotenciometro = leerPotenciometro(); //Lee estado inicial
  tiempoAnterior = millis(); //Guarda el tiempo actual para empezar a contar
}


void loop() {
  //Mostramos el tiempo en el display
  mostrarTiempo(segundosTotales);

  //Leemos el giro y el botón del potenciometro
  ajustarTiempo();
  manejarBoton();

  //Lógica de la cuenta regresiva
  if (estaCorriendo && (millis() - tiempoAnterior >= 1000)) {
    tiempoAnterior += 1000; 
    
    if (segundosTotales > 0) {
      //Si todavia queda tiempo resto un segundo
      segundosTotales--;
      //Sonido corto del buzzer
      sonidoTick();
    }

    if (segundosTotales == 0) {
      //Si el tiempo llega 0 avisa de que termino
      estaCorriendo = false;
      fin = true;
      digitalWrite(pinLed, HIGH); 
      //Sonido largo del buzzer
      sonidoFin(); 
    }
  }
}
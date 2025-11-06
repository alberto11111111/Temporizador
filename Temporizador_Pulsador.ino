//Pines del display 7 segmentos
//Creamos un array para guardar los pines de los segmentos 
const int pinesSegmentos[8] = {
  6,  // a
  7,  // b
  8,  // c
  9,  // d
  10, // e
  11, // f
  12, // g
  13  // dp
};

//Pines de los digitos
//Creamos otro array para los 4 pines que encienden cada dígito
const int pinesDigitos[4] = {5, 4, 3, 2};

//Definimos el botón y el led
#define pinBoton A0 
#define pinLed A1  

//Variables 
// Definimos los estados que tendra el temporizador
#define estado_corriendo 1
#define estado_pausado 0
#define estado_fin 2
//Empieza pausado
int estado = estado_pausado; 

// Variables para guardar el tiempo
int minutos = 25;
int segundos = 0;
unsigned long tiempoAnterior = 0;

//Variables para el botón
//Pulsación corta
#define tiempo_pulsacion_corta 30   
//Pulsacion larga(reset)
#define tiempo_pulsacion_larga 1000 

//Guardo el estado anterior del boton
bool botonAnterior = true;        
unsigned long tiempoCambioBoton = 0; 
bool reset = false;      

//Tabla para los números (0-9)
//Indica segmentos encender para cada número {a,b,c,d,e,f,g}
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

//Función para encender los segmentos de 1 dígito 
void encenderSegmentos(int digito) {
  //Bucle para recorrer los 7 segmentos 
  for (int i = 0; i < 7; i++) {
    digitalWrite(pinesSegmentos[i], numeros[digito][i]);
  }
  digitalWrite(pinesSegmentos[7], LOW); // Apago el punto decimal
}

//Función para apagar todos los dígitos
void apagarDigitos() {
  //Ponemos todos los pines de los dígitos en HIGH
  for (int i = 0; i < 4; i++) {
    digitalWrite(pinesDigitos[i], HIGH);
  }
}

//Función para mostrar el tiempo 
void mostrarTiempo(int mm, int ss) {
  //Separamos los minutos y segundos en 4 dígitos individuales
  int d[4] = { mm / 10, mm % 10, ss / 10, ss % 10 };

  //Bucle de multiplexado
  for (int i = 0; i < 4; i++) {
    //Preparamos los segmentos para el número que toca 
    encenderSegmentos(d[i]);
    //Encendemos solo el dígito que toca 
    digitalWrite(pinesDigitos[i], LOW);
    //Lo dejo encendido un periodo corto de tiempo 
    delay(2);
    //Apago ese dígito
    digitalWrite(pinesDigitos[i], HIGH);
  }
}

//Función para resetear el tiempo
void resetear() {
  minutos = 25;
  segundos = 0;
  estado = estado_pausado; // Lo dejo en pausa, listo para empezar
  digitalWrite(pinLed, LOW); // Apago el LED de "terminado"
  tiempoAnterior = millis(); // Reinicio el reloj de 1 segundo
}


void setup() {
  //Ponemos todos los pines del display como salida(OUTPUT)
  for (int i = 0; i < 8; i++) pinMode(pinesSegmentos[i], OUTPUT);
  for (int i = 0; i < 4; i++) pinMode(pinesDigitos[i], OUTPUT);

  //Configuramos el botón como entrada 
  pinMode(pinBoton, INPUT_PULLUP);
  
  //El LED es una salida
  pinMode(pinLed, OUTPUT);
  digitalWrite(pinLed, LOW); 

  //Apagamos los digitos del display
  apagarDigitos(); 
  //Guardamos el tiempo actual para empezar a contar
  tiempoAnterior = millis(); 
}


void loop() {
  //Guardamos el tiempo actual al inicio de cada vuelta
  unsigned long ahora = millis();

  //Refrescamos el display según el estado 
  if (estado == estado_corriendo) {
    // Si está corriendo, se mostrara el tiempo descendiendo como una cuenta atras
    mostrarTiempo(minutos, segundos);
    
  } 
  else if (estado == estado_pausado) {
    // Si está en pausa, se mostrara el tiempo fijo
    mostrarTiempo(minutos, segundos);
    delay(2); 
    
  } 
  else { 
    // Si terminó se apaga el display
    apagarDigitos();
    //Se enciende el LED porque el temporizador ha terminado
    digitalWrite(pinLed, (ahora / 300) % 2); 
    delay(2);
  }

  //Lógica de cuenta atrás 
  // Miro si está funcionando y si ya pasó 1 segundo(1000ms)
  if (estado == estado_corriendo && (ahora - tiempoAnterior >= 1000)) {
    tiempoAnterior += 1000; 

    // Lógica para restar tiempo
    if (segundos == 0) {
      //Si los segundos son 0
      if (minutos == 0) {
        //Y los minutos también son 0
        estado = estado_fin; //El temporizador ha terminado
        digitalWrite(pinLed, HIGH); //Se enciende el LED
      } else {
        //Si los segundos son 0 pero quedan minutos
        minutos--;    //Resto 1 minuto
        segundos = 59; //Y pongo los segundos en 59
      }
    } else {
      //Si no es 0, solo resto 1 segundo
      segundos--;
    }
  }

  //Gestión del botón
  // Leemos el botón 
  bool botonAhora = digitalRead(pinBoton);

  //Revisamos si el estado del botón cambió 
  if (botonAhora != botonAnterior && (ahora - tiempoCambioBoton) > tiempo_pulsacion_corta) {
    tiempoCambioBoton = ahora; //Guardamos el tiempo de este cambio
    botonAnterior = botonAhora;  //Guardamos el estado actual

    if (botonAhora == false) { //Sise acaba de apretar el boton
      reset = false; 
    
    } else { 
      //si lo acabo de soltar y la pulsacion no fue larga
      if (!reset) {
        if (estado == estado_pausado) {
          estado = estado_corriendo; //Si estaba en pausa, arranca
          tiempoAnterior = ahora; 
        } 
        else if (estado == estado_corriendo) {
          estado = estado_pausado; //Si estaba corriendo, se pausa
        } 
        else if (estado == estado_fin) {
          resetear(); //Si había terminado, se resetea a 25:00
        }
      }
    }
  }


  //Si ya pasó más de 1 segundo apretado, significa que la pulsacion fue larga
  if (botonAhora == false && !reset && (ahora - tiempoCambioBoton) > tiempo_pulsacion_larga) {
    resetear(); //Reseteamos el temporizador a 25:00
    reset = true; 
  }
}
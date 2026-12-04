#include <SoftwareSerial.h>  // Librería que facilitará la comunicación
#include <DHT.h>             // Librería para leer el sensor DHT
#include <Servo.h>           // Librería para controlar servomotores

#define DHTPIN 2
#define DHTTYPE DHT11
#define SERVOPIN 6           // Pin de señal PWM para el servomotor
#define TRIGPIN 8            // Pin de disparo (emite el pulso)
#define ECHOPIN 9            // Pin de eco (recibe el rebote)

DHT dht(DHTPIN, DHTTYPE);
Servo miServo;                    // Llamamos al servomotor miServo
SoftwareSerial mySerial(10, 11);  // RX, TX

long nextMillis1;                 // Marca de tiempo (en ms) para la próxima lectura de temperatura y humedad
long interval1 = 3000;            // 3 segundos para el sensor de H y T

const int ledtr = 13;             // LED en el pin 13
long nextMillisLed;               // Momento (en ms) en que se debe apagar el LED
bool ledEncendido = false;        // Indica si el LED está encendido esperando a ser apagado

bool esperandoTimeout = false;    // Indica si estamos esperando a confirmar que el sensor DHT11 falla
long nextTimeoutHT;               // Momento (en ms) en que se confirma el fallo del DHT11

bool esperandoTimeoutDist = false;// Indica si el ultrasónico lleva fallando o fuera de rango
long nextTimeoutDist = 0;         // Marca de tiempo (en ms) límite antes de lanzar la alarma (código 13)

long nextMillisHB;                // Momento (en ms) en que toca enviar el siguiente latido
const long intervalHB = 2000;     // Un latido cada 2 segundos

// Variable para controlar si el satélite tiene que enviar datos o no
bool enviarDatos = true;

// Variables para media móvil de 10 valores y alarma por límite
bool calcularEnSatelite = false;  // Por defecto calcula en tierra (false)
float ultimasTemp[10];            // Vector con las últimas 10 temperaturas
int numLecturas = 0;              // Contador de las lecturas que llevamos (hasta 10)
int indiceTemp = 0;               // Posición circular donde guardar la siguiente
float limiteTemp = 30.0;          // Valor límite por defecto
int consecutivasSup = 0;          // Contador de medias consecutivas > límite

// Variables de control del barrido del servo
int anguloActual = 0;             // Ángulo actual del servo (0 a 180 grados)
int pasoAngulo = 5;               // Grados que avanza en cada paso (positivo = ida, negativo = vuelta)
long nextMillisServo = 0;         // Marca de tiempo para el próximo paso
long intervalServo = 100;         // Tiempo (en ms) entre cada paso del servo

// Variables de control del disparo ultrasónico
long nextMillisSensorU = 0;       // Marca de tiempo para la próxima lectura
long intervalSensorU = 1000;      // Intervalo de 1 segundo (1000 ms) entre lecturas
int estadoUltrasonico = 0;        // Controla en qué fase del disparo estamos (0, 1 o 2)
long nextMicrosSensorU = 0;       // Marca de tiempo en microsegundos para el pulso
bool enviarDist = true;           // Controla si el satélite envía datos de distancia (código 12 y 14)

// Constantes de la orbita
const double G = 6.67430e-11;                      // Constante de gravitación universal (m^3 kg^-1 s^-2)
const double M = 5.97219e24;                       // Masa total de la Tierra (kg)
const double R_EARTH = 6371000;                    // Radio medio de la Tierra (m)
const double ALTITUDE = 400000;                    // Altitud de la órbita circular sobre la superficie terrestre (m)
const double EARTH_ROTATION_RATE = 7.2921159e-5;   // Velocidad angular de rotación de la Tierra sobre su eje (rad/s)
const unsigned long MILLIS_BETWEEN_UPDATES = 1000; // Tiempo en milisegundos entre cada cálculo y envío de posición orbital (1 s)
const double TIME_COMPRESSION = 90.0;              // Factor de aceleración del tiempo (90x: simula una órbita de ~90 min en ~1 min)

unsigned long nextUpdateOrbita;                    // Marca de tiempo (en ms) en la que corresponde calcular la siguiente posición orbital
double real_orbital_period;                        // Periodo orbital real en segundos calculado mediante la tercera ley de Kepler
double r_orbita;                                   // Radio total de la órbita desde el centro de la Tierra (R_EARTH + ALTITUDE, en m)


// FUNCIONES 

// Calcula la suma de todos los bytes del mensaje truncada a 1 byte (0-255)
byte calcularChecksum(String msg) {
  byte suma = 0;
  for (int i = 0; i < msg.length(); i++) {
    suma += (byte)msg[i];
  }
  return suma;
}

// Envía datos a la estación de tierra garantizando la estabilidad del servomotor
void enviarMensaje(String msg) {
  byte cs = calcularChecksum(msg);                // Calcula el checksum del mensaje original
  String tramaCompleta = msg + "*" + String(cs);  // Añade "*<checksum>" al final

  miServo.detach();
  mySerial.println(tramaCompleta);  // Envía la trama con el checksum al final
  miServo.attach(SERVOPIN);
  miServo.write(anguloActual);

  digitalWrite(ledtr, HIGH);
  ledEncendido = true;
  nextMillisLed = millis() + 100;
}

// Apaga el LED indicador de transmisión cuando expira su temporizador
void gestionarLed() {
  if (ledEncendido && millis() >= nextMillisLed) {
    digitalWrite(ledtr, LOW);   // Apaga el LED indicador de transmisión
    ledEncendido = false;       // Actualiza el estado del LED a apagado
  }
}

// Recibe y procesa las órdenes enviadas desde la estación de tierra
void procesarOrdenesTierra() {
  if (mySerial.available()) {                               // Comprueba si han llegado datos desde la estación de tierra
    String comando = mySerial.readStringUntil('\n');        // Lee el mensaje completo hasta el salto de línea
    comando.trim();                                         // Elimina espacios en blanco o saltos de línea sobrantes
    int fin = comando.indexOf(':', 0);                      // Busca la posición del carácter ':' que separa código y valor

    if (fin != -1) {                                        // Verifica que el mensaje recibido tenga un formato válido con ':'
      int codigo = comando.substring(0, fin).toInt();       // Extrae y convierte a entero el código de la orden recibida
      
      if (codigo == 3) {                                    // Código 3: detener envío de datos de temperatura y humedad
        enviarDatos = false;
        Serial.println(comando);
      } else if (codigo == 4) {                             // Código 4: reanudar envío de datos
        enviarDatos = true;
        Serial.println(comando);
      } else if (codigo == 9) {                             // Código 9: elegir dónde se calcula la media (1=satélite, 0=tierra)
        int modo = comando.substring(fin + 1).toInt();
        calcularEnSatelite = (modo == 1);
        consecutivasSup = 0;
        Serial.println(comando);
      } else if (codigo == 10) {                            // Código 10: actualizar temperatura límite
        limiteTemp = comando.substring(fin + 1).toFloat();
        consecutivasSup = 0;
        Serial.println(comando);
      } else if (codigo == 12) {                            // Código 12: pausar transmisión de distancia
        enviarDist = false;
        esperandoTimeoutDist = false;
      } else if (codigo == 14) {                            // Código 14: reanudar transmisión de distancia
        enviarDist = true;
      } else if (codigo == 15) {                            // Código 15: cambiar periodo T/H
        interval1 = comando.substring(fin + 1).toInt();
        nextMillis1 = millis() + interval1;
      } else if (codigo == 16) {                            // Código 16: cambiar periodo ultrasónico
        intervalSensorU = comando.substring(fin + 1).toInt();
        nextMillisSensorU = millis() + intervalSensorU;
      } else if (codigo == 17) {                            // Código 17: cambiar velocidad del servo
        intervalServo = comando.substring(fin + 1).toInt();
        nextMillisServo = millis() + intervalServo;
      }
    }
  }
}

// Envía una señal periódica (latido) para confirmar conexión con tierra
void enviarLatido() {
  if (millis() >= nextMillisHB) {
    enviarMensaje("4:");                   // Envía trama de latido ("4:")
    nextMillisHB = millis() + intervalHB;  // Programa el siguiente latido dentro de 2 segundos
  }
}

// Lee el sensor DHT11, calcula medias si corresponde y gestiona sus alarmas
void gestionarSensorDHT11() {
  if (millis() >= nextMillis1) {
    if (enviarDatos == true) {              // Solo lee y transmite si tierra no ha pausado el envío (código 3)
      float h = dht.readHumidity();         // Lee la humedad relativa (%)
      float t = dht.readTemperature();      // Lee la temperatura (°C)
     
      if (isnan(h) || isnan(t)) {           // Comprueba si el sensor devolvió un error de lectura
        if (!esperandoTimeout) {            // Si es el primer fallo detectado, inicia temporizador
          esperandoTimeout = true;
          nextTimeoutHT = millis() + 5000;  // 5 segundos para confirmar avería permanente
        }
        enviarMensaje("5:Error al leer el sensor DHT11");
      } else {
        esperandoTimeout = false;           // La lectura fue válida, cancela espera de fallo

        ultimasTemp[indiceTemp] = t;        // Almacena la temperatura actual en la lista circular
        indiceTemp = (indiceTemp + 1) % 10; // Avanza el índice circular
        if (numLecturas < 10) {
          numLecturas++;
        }

        if (calcularEnSatelite) {           // Si el modo de cálculo a bordo está activo (orden 9:1)
          float suma = 0;
          for (int i = 0; i < numLecturas; i++) {
            suma = suma + ultimasTemp[i];
          }
          float media = suma / numLecturas;

          enviarMensaje("1:" + String(t) + ":" + String(h) + ":" + String(media));

          if (media > limiteTemp) {
            consecutivasSup++;
            if (consecutivasSup >= 3) {
              enviarMensaje("2:");          // Alarma por sobretemperatura sostenida
              consecutivasSup = 0;
            }
          } else {
            consecutivasSup = 0;
          }
        } else {                            // Si el cálculo de media se realiza en tierra (orden 9:0)
          enviarMensaje("1:" + String(t) + ":" + String(h));
        }
      }
    }
    
    if (esperandoTimeout && (millis() >= nextTimeoutHT)) {
      enviarMensaje("3:");                  // Código 3: alarma de fallo del DHT11 en tierra
    }
    nextMillis1 = millis() + interval1;     // Programa el siguiente ciclo de lectura
  }
}

// Controla el movimiento de barrido continuo (0° a 180° y vuelta) del servomotor
void moverServomotor() {
  if (millis() >= nextMillisServo) {
    anguloActual = anguloActual + pasoAngulo;
    if (anguloActual >= 180) {
      anguloActual = 180;
      pasoAngulo = pasoAngulo * -1;
    } else if (anguloActual <= 0) {
      anguloActual = 0;
      pasoAngulo = pasoAngulo * -1;
    }

    miServo.write(anguloActual);
    nextMillisServo = millis() + intervalServo;
  }
}

// Ejecuta la máquina de estados no bloqueante para medir distancia con el HC-SR04
void gestionarUltrasonico() {
  if (enviarDist == true) {
    if (estadoUltrasonico == 0 && millis() >= nextMillisSensorU) {
      digitalWrite(TRIGPIN, LOW);
      nextMicrosSensorU = micros() + 2;
      estadoUltrasonico = 1;

    } else if (estadoUltrasonico == 1 && micros() >= nextMicrosSensorU) {
      digitalWrite(TRIGPIN, HIGH);
      nextMicrosSensorU = micros() + 10;
      estadoUltrasonico = 2;

    } else if (estadoUltrasonico == 2 && micros() >= nextMicrosSensorU) {
      digitalWrite(TRIGPIN, LOW);

      long duracion = pulseIn(ECHOPIN, HIGH, 30000);
      float d = (duracion * 0.0343) / 2.0;

      if (duracion == 0 || d < 2.0 || d > 400.0) {
        if (!esperandoTimeoutDist) {
          esperandoTimeoutDist = true;
          nextTimeoutDist = millis() + 5000;
        }
        if (millis() >= nextTimeoutDist) {
          enviarMensaje("13:");             // Código 13: alarma de fallo del sensor de distancia
        } else {
          enviarMensaje("11:" + String(anguloActual) + ":0");
        }
      } else {
        esperandoTimeoutDist = false;
        enviarMensaje("11:" + String(anguloActual) + ":" + String(d));
      }

      estadoUltrasonico = 0;
      nextMillisSensorU = millis() + intervalSensorU;
    }
  }
}

// Función que controla el tiempo, calcula (X, Y, Z) y envía la órbita a Tierra
void simularOrbita(double inclination, int ecef) {
  unsigned long currentTime = millis();                         // Obtiene el tiempo actual desde el arranque del Arduino (en ms)
  if (currentTime >= nextUpdateOrbita) {                        // Comprueba si ha pasado el intervalo de actualización (1000 ms)
    double time = (currentTime / 1000.0) * TIME_COMPRESSION;    // Convierte ms a segundos y aplica la compresión temporal (90x)
    double angle = 2 * PI * (time / real_orbital_period);       // Calcula el ángulo orbital recorrido en radianes (2*pi*t/T)
    double x = r_orbita * cos(angle);                           // Proyección en el eje X (apunta hacia el ecuador, en metros)
    double y = r_orbita * sin(angle) * cos(inclination);        // Proyección en el eje Y (apunta al meridiano de Greenwich, en metros)
    double z = r_orbita * sin(angle) * sin(inclination);        // Proyección en el eje Z (polo norte; vale 0 si inclinación = 0)

    if (ecef) {                                                 // Si ecef=1, aplica la rotación de la Tierra sobre su eje (sistema fijo a Tierra)
      double theta = EARTH_ROTATION_RATE * time;                // Ángulo que ha girado la Tierra en ese tiempo
      double x_ecef = x * cos(theta) - y * sin(theta);          // Nueva coordenada X compensando la rotación terrestre
      double y_ecef = x * sin(theta) + y * cos(theta);          // Nueva coordenada Y compensando la rotación terrestre
      x = x_ecef;                                               // Actualiza X con el valor rotado
      y = y_ecef;                                               // Actualiza Y con el valor rotado
    }

    // Envía las coordenadas con el código 18 ("18:X:Y:Z") y checksum mediante enviarMensaje()
    enviarMensaje("18:" + String(x, 2) + ":" + String(y, 2) + ":" + String(z, 2));
    nextUpdateOrbita = currentTime + MILLIS_BETWEEN_UPDATES;    // ORBITA // Programa el instante de la próxima actualización orbital (dentro de 1000 ms)
  }
}

void setup() {
  Serial.begin(9600);    // Inicia la comunicación serie con el PC 
  mySerial.begin(9600);  // Inicia la comunicación serie con la estación de tierra

  dht.begin();               // Inicializa el sensor de temperatura y humedad DHT11
  miServo.attach(SERVOPIN);  // Asocia el servo al pin 6
  miServo.write(0);          // Posiciona el servo en 0 grados al arrancar
  
  pinMode(ledtr, OUTPUT);      
  pinMode(TRIGPIN, OUTPUT);    
  pinMode(ECHOPIN, INPUT);    
  digitalWrite(TRIGPIN, LOW);  

  // Inicialización de los parámetros físicos de la órbita circular
  r_orbita = R_EARTH + ALTITUDE;                                    // Calcula el radio orbital sumando radio terrestre y altitud (6.771.000 m)
  real_orbital_period = 2 * PI * sqrt(pow(r_orbita, 3) / (G * M));  // Calcula el periodo orbital real en segundos: T = 2*pi*sqrt(r^3 / GM)
  
  nextMillis1 = millis() + interval1;                  // Programa la primera lectura del DHT11
  nextMillisHB = millis() + intervalHB;                // Programa el primer envío de latido
  nextMillisSensorU = millis() + intervalSensorU;      // Programa la primera medición ultrasónica
  nextMillisServo = millis() + intervalServo;          // Programa el primer paso de giro del servo
  nextUpdateOrbita = millis() + MILLIS_BETWEEN_UPDATES;// Programa la primera actualización de posición orbital
}

void loop() {
  gestionarLed();           // Llama a la función que gestiona el led de comunicaciones
  procesarOrdenesTierra();  // Llama a la función que procesa las órdenes recibidas de tierra
  enviarLatido();           // Llama a la función que envía el latido
  gestionarSensorDHT11();   // Llama a la función que gestiona el sonsor de temperatura y humedad
  moverServomotor();        // Llama a la función que mueve el Servo
  gestionarUltrasonico();   // Llama a la función que gestiona el sensor ultrasonico
  simularOrbita(0, 0);      // Llama a la función de órbita (inclinación 0 = ecuatorial, ecef 0 = inercial)
}
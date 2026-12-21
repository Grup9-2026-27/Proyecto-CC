INTRODUCCIÓN:

Somos el grupo 9, integrado por Pau Gabrysiak, Néstor Lombarte e Irati Vinyets. Esta entrega es la Versión 4 del proyecto realizado en clase.

<img width="303.2" height="202.4" alt="IMG_4285" src="https://github.com/user-attachments/assets/50ac5124-b5fe-4102-b2ae-ab16fe377565" />


INFORMACIÓN SOBRE LA ENTREGA:

El objetivo de este proyecto es desarrollar una simulación de un sistema de comunicación entre un satélite y una estación de tierra mediante el uso de programación en Python y Arduino. El sistema permite simular el envío de información sobre las condiciones ambientales en las que se encuentra el satélite y su órbita, así como la comunicación entre ambos dispositivos.

Para llevar a cabo esta parte del proyecto, se han ampliado los tres códigos que tenemos: uno en Python y dos en Arduino. Cada uno de ellos desempeña una función específica dentro del sistema y, en conjunto, permiten establecer la comunicación entre el satélite, la estación terrestre y el ordenador.

El primer código de Arduino corresponde al Arduino Satélite, que actúa como transmisor. Su función principal es recopilar los datos de temperatura, humedad, distancia y órbita y enviarlos a través del canal de comunicación mySerial. De esta manera, el satélite puede transmitir la información a la estación terrestre.

El segundo código corresponde al Arduino Tierra, que funciona como receptor. Este dispositivo se comunica con el satélite, recibe los datos transmitidos mediante mySerial y permite que la información llegue al ordenador para su posterior procesamiento y visualización. También incluye el sistema de alarmas, que consisten en el encendido de un led si se detectan fallos en la comunicación entre Arduinos, en el sensor de temperatura y humedad o en el sensor ultrasónico (cada tipo de fallo tiene su propio led), además de la activación de una alarma sonora si el usuario no muestra señales de haber visto el aviso que aparece en la interfaz gráfica. También se muestra en la interfaz un botón para silenciar el buzzer si el usuario no quiere que suene, de esta manera se evitan molestias o interrupciones.

Por último, el código desarrollado en Python establece la comunicación entre el ordenador y el Arduino Tierra. Además, se encarga de configurar y controlar una interfaz gráfica de usuario, diseñada para facilitar la interacción con el sistema. Mediante esta interfaz el usuario puede consultar y controlar la información recibida además de confirmar la visualización de las alarmas y del malfuncionamiento de los sensores. Algunos de los controles que aparecen en esta interfaz son la posibilidad de iniciar, pausar y reanudar la entrada de datos del sensor de humedad y temperatura y decidir dónde se realiza el cálculo de la media de temperaturas. La interfaz también incluye un radar que muestra la proximidad de objetos a tiempo real, con un cambio de color en el radar cuando hay algo que se aproxima más de lo previsto, una representación del movimiento orbital del satélite alrededor de la Tierra, tanto vista desde el polo norte (para ver la órbita del satélite), en 3D para observar donde esta en tiempo real y finalmente en un mapa en 2D para visualizar por donde pasa, además de una linea que predice donde deberá situarse el satélite en los próximos envios. La interfaz proporciona unos botones para poder modificar el periodo de envío de datos tanto de temperatura como de radar de distancia, además de poder direccionar el servomotor en un ángulo en específico si hay alguna emergencia.  Para terminar, en la interfaz aparece un botón para activar y desactivar un ventilador que sirve como método refrigerante del satélite si la temperatura supera un límite establecido por el usuario. Este ventilador también se puede manipular manualmente.

Además de los tres códigos principales, el proyecto incluye nueve tests unitarios cuyo objetivo es comprobar que los diferentes componentes de los códigos de Arduino funcionan correctamente y que las conexiones necesarias están bien establecidas. Estos tests permiten verificar el funcionamiento de los elementos individuales del sistema y detectar posibles errores antes de realizar pruebas del conjunto completo.

Los cuatro tests unitarios desarrollados en la versión 1 del proyecto son los siguientes:

- Comunicación Placa-Portátil: comprueba que la comunicación entre la placa Arduino y el ordenador es estable y funciona correctamente.

- Comunicación entre Arduinos: verifica que la transmisión de datos entre el Arduino Satélite y el Arduino Tierra es estable y funciona correctamente.

- LEDs: comprueba que los LED funcionan correctamente y están bien conectados a las placas Arduino.

- Sensor de temperatura y humedad: verifica que el sensor funciona correctamente y está bien conectado, permitiendo obtener los datos ambientales necesarios para la simulación.

En la versión 2 se desarrollaron nuevos tests unitarios para comprobar el correcto funcionamiento de los elementos incorporados en esta etapa, estructurados en dos tests individuales y una carpeta específica dedicada al sistema de alarmas que agrupa tres tests distintos:

- Sensor ultrasónico: comprueba que el sensor de distancia funciona correctamente y está bien conectado, permitiendo realizar mediciones fiables.

- Integración del sensor ultrasónico con el servomotor: verifica que el barrido del servomotor y la toma de lecturas del sensor ultrasónico funcionan de manera conjunta y sincronizada, sin interferencias entre ambos componentes.

- Sistema de alarmas (carpeta con tres tests): comprueba el correcto funcionamiento de los avisos visuales y acústicos ante distintas fallos del sistema a través de tres pruebas independientes:
  - Alarma por fallo de comunicación: verifica la activación de la alerta cuando se interrumpe la transmisión de datos entre el satélite y la estación de tierra.
 
  - Alarma por fallo del sensor de temperatura y humedad: comprueba que el sistema detecta y notifica correctamente un error de lectura en el sensor.

  - Alarma por fallo del sensor ultrasónico: valida que el sistema dispara el aviso correspondiente ante fallos o lecturas fuera de rango en el sensor de distancia.

Para las versiones 3 y 4 no ha sido necesaria la creación de ningun test unitario ya que las nuevas incorporaciones se encuentran mayoritariamente en la interfaz gráfica y la comprobación de la correcta comunicación entre Arduinos a través del LoRa se realiza con el test unitario de alarma por fallo de comunicación.

La integración de los tres códigos constituye la base del funcionamiento del proyecto. Para conseguirlo, es necesario que los dos programas de Arduino gestionen correctamente la transmisión y recepción de los datos, mientras que Python se encarga de interpretar la información recibida y presentarla de manera visual y accesible. Asimismo, los tests unitarios permiten comprobar por separado el funcionamiento de los componentes principales y facilitan la identificación de posibles fallos.

ACLARACIÓN DEL USO DE LA IA:

Durante el desarrollo de este proyecto, nuestro equipo ha usado la Inteligencia Artificial como apoyo de aprendizaje. La hemos usado principalmente en los pasos con un nivel más elevado, donde la comunicación entre placas y la integración del sistema requería soluciones específicas.
El uso de la IA se ha estructurado en los siguientes puntos clave:
- Comprensión e integración de funciones no mencionadas en la guía: La IA nos ha servido para implementar funciones esenciales que garantizaran la estabilidad de la comunicación y el procesamiento de datos en Arduino, las cuales teníamos que encontrar por nuestra cuenta. 
  En la primera versión destacan:
  
  - mensajePC.trim(): Utilizada para limpiar espacios en blanco y caracteres invisibles de salto de línea de los mensajes recibidos antes de procesarlos.

  - mySerial.readStringUntil('\n'): Para asegurar una lectura completa de los comandos procedentes del PC hasta encontrar el carácter de fin de línea.

  En la segunda y la tercera versión:
  - comando.indexOf( , ): En nuestro caso usada para buscar la posición del carácter ':' que separa código y valor.

  - comando.substring( , ).toInt(): Para extraer y convertir a un número entero el código de la orden recibida.

  - enviarMensaje(" " + String() + " " + String() + " " + String()): Para enviar un string a partir de una función de una manera más eficiente.
  
  En la cuarta versión la IA nos ha ayudado a escribir los códigos del ventilador y varias de las nuevas incorporaciones en la interfaz gráfica.

- Resolución de bloqueos en algunos pasos: En las etapas más avanzadas, recurrimos a la IA cuando no sabíamos qué función o estructura utilizar. 

- Detección de errores: Utilizamos la IA como asistente de depuración cuando el código presentaba fallos. Esta nos ayudó a identificar posibles orígenes del problema y nos ofreció alternativas para solucionarlos.

- Comentarios: Hemos utilizado la Inteligencia Artificial para ayudarnos a redactar los comentarios del código de Python ya que, debido a su complejidad, consideramos que requería explicaciones detalladas. Para ello, hemos consultado el funcionamiento de algunas funciones y utilizado las explicaciones obtenidas para documentar el código de forma clara y extensa, facilitando su comprensión.

En conclusión, la Inteligencia Artificial ha actuado como una herramienta de ayuda cuando encontrábamos errores de código y nos ha permitido entender en profundidad el funcionamiento de este.

ENLACE DE VÍDEO

En este vídeo se muestra el funcionamiento del montaje de los arduinos y de la interfaz gráfica:
https://drive.google.com/file/d/1-IIMGrxBGVA5DWlYN-pBIOmRNnj4HoID/view?usp=drive_link


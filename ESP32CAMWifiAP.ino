#include <ArduinoWebsockets.h>
#include "esp_http_server.h"
#include "esp_timer.h"
#include "esp_camera.h"
#include "camera_index.h"
#include "Arduino.h"
#include "fd_forward.h"
#include "fr_forward.h"
#include "fr_flash.h"

const char* ssid = "ESP32CAM-192.168.4.1";
const char* password = "12345678";

#define ENROLL_CONFIRM_TIMES 5
#define FACE_ID_SAVE_NUMBER 7

// Select camera model
//#define CAMERA_MODEL_WROVER_KIT
//#define CAMERA_MODEL_ESP_EYE
//#define CAMERA_MODEL_M5STACK_PSRAM
//#define CAMERA_MODEL_M5STACK_WIDE
#define CAMERA_MODEL_AI_THINKER
#include "camera_pins.h"

using namespace websockets;
WebsocketsServer socket_server;

camera_fb_t * fb = NULL;

long current_millis;
long last_detected_millis = 0;

#define relay_pin 12 // pin 12 can also be used
#define LEDPIN 4// pin 12 can also be used
unsigned long door_opened_millis = 0;

byte WifiMode=0; // =0 ,access point mode . =1 client mode
long interval = 1000;           // open lock for ... milliseconds
bool face_recognised = false;

void app_facenet_main();
void app_httpserver_init();


typedef struct
{
  uint8_t *image;
  box_array_t *net_boxes;
  dl_matrix3d_t *face_id;
} http_img_process_result;


static inline mtmn_config_t app_mtmn_config()
{
  mtmn_config_t mtmn_config = {0};
  mtmn_config.type = FAST;
  mtmn_config.min_face = 80;
  mtmn_config.pyramid = 0.707;
  mtmn_config.pyramid_times = 4;
  mtmn_config.p_threshold.score = 0.6;
  mtmn_config.p_threshold.nms = 0.7;
  mtmn_config.p_threshold.candidate_number = 20;
  mtmn_config.r_threshold.score = 0.7;
  mtmn_config.r_threshold.nms = 0.7;
  mtmn_config.r_threshold.candidate_number = 10;
  mtmn_config.o_threshold.score = 0.7;
  mtmn_config.o_threshold.nms = 0.7;
  mtmn_config.o_threshold.candidate_number = 1;
  return mtmn_config;
}
mtmn_config_t mtmn_config = app_mtmn_config();

face_id_name_list st_face_list;
static dl_matrix3du_t *aligned_face = NULL;

httpd_handle_t camera_httpd = NULL;

typedef enum
{
  START_STREAM,
  START_DETECT,
  SHOW_FACES,
  START_RECOGNITION,
  START_ENROLL,
  ENROLL_COMPLETE,
  DELETE_ALL,
} en_fsm_state;
en_fsm_state g_state;

typedef struct
{
  char enroll_name[ENROLL_NAME_LEN];
} httpd_resp_value;

httpd_resp_value st_name;
void StartCamera()
{
   camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  //init with high specs to pre-allocate larger buffers
  if (psramFound())
  {
    config.frame_size = FRAMESIZE_UXGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } 
  else 
  {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

#if defined(CAMERA_MODEL_ESP_EYE)
  pinMode(13, INPUT_PULLUP);
  pinMode(14, INPUT_PULLUP);
#endif

  // camera init
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) 
  {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }
  else 
  {
    Serial.println(" CAMERA INIT SUCCESS!");
  }

  sensor_t * s = esp_camera_sensor_get();
  s->set_framesize(s, FRAMESIZE_QVGA);

#if defined(CAMERA_MODEL_M5STACK_WIDE)
  s->set_vflip(s, 1);
  s->set_hmirror(s, 1);
#endif

// chieu quay ESP32 CAM
  s->set_vflip(s, 1); // cong USB phia duoi
  //s->set_vflip(s, 0); // cong USB phia tren

}
void StartServer()
{
   app_httpserver_init();
   app_facenet_main();
   socket_server.listen(82);
}

void StartWifi()
{
  if(WifiMode==0)
  {
     
    WiFi.softAP(ssid,password);
    delay(100);  // small delay for stability
    
    IPAddress IP = WiFi.softAPIP();
    Serial.println("Access Point started");
    Serial.print("IP address: ");
    Serial.println(IP);
    WiFi.setSleep(false);
  
    StartServer();
  
    Serial.print("Camera Ready! Use 'http://");
    Serial.print(IP);
    Serial.println("' to connect");
  }
  else
  {
     
      
  }
}


static esp_err_t index_handler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html");
  httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
  return httpd_resp_send(req, (const char *)index_ov2640_html_gz, index_ov2640_html_gz_len);
}

httpd_uri_t index_uri = {
  .uri       = "/",
  .method    = HTTP_GET,
  .handler   = index_handler,
  .user_ctx  = NULL
};

void app_httpserver_init ()
{
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  if (httpd_start(&camera_httpd, &config) == ESP_OK)
    Serial.println("httpd_start");
  {
    httpd_register_uri_handler(camera_httpd, &index_uri);
  }
}

void app_facenet_main()
{
  face_id_name_init(&st_face_list, FACE_ID_SAVE_NUMBER, ENROLL_CONFIRM_TIMES);
  aligned_face = dl_matrix3du_alloc(1, FACE_WIDTH, FACE_HEIGHT, 3);
  read_face_id_from_flash_with_name(&st_face_list);
}

static inline int do_enrollment(face_id_name_list *face_list, dl_matrix3d_t *new_id)
{
  ESP_LOGD(TAG, "START ENROLLING");
  int left_sample_face = enroll_face_id_to_flash_with_name(face_list, new_id, st_name.enroll_name);
  ESP_LOGD(TAG, "Face ID %s Enrollment: Sample %d",
           st_name.enroll_name,
           ENROLL_CONFIRM_TIMES - left_sample_face);
  return left_sample_face;
}

static esp_err_t send_face_list(WebsocketsClient &client)
{
  client.send("delete_faces"); // tell browser to delete all faces
  face_id_node *head = st_face_list.head;
  char add_face[64];
  for (int i = 0; i < st_face_list.count; i++) // loop current faces
  {
    sprintf(add_face, "listface:%s", head->id_name);
    client.send(add_face); //send face to browser
    head = head->next;
  }
}

static esp_err_t delete_all_faces(WebsocketsClient &client)
{
  delete_face_all_in_flash_with_name(&st_face_list);
  client.send("delete_faces");
}

void handle_message(WebsocketsClient &client, WebsocketsMessage msg)
{
  if (msg.data() == "stream") {
    g_state = START_STREAM;
    client.send("STREAMING");
  }
  if (msg.data() == "detect") {
    g_state = START_DETECT;
    client.send("DETECTING");
  }
  if (msg.data().substring(0, 8) == "capture:") {
    g_state = START_ENROLL;
    char person[FACE_ID_SAVE_NUMBER * ENROLL_NAME_LEN] = {0,};
    msg.data().substring(8).toCharArray(person, sizeof(person));
    memcpy(st_name.enroll_name, person, strlen(person) + 1);
    client.send("CAPTURING");
  }
  if (msg.data() == "recognise") {
    g_state = START_RECOGNITION;
    client.send("RECOGNISING");
  }
  if (msg.data().substring(0, 7) == "remove:") {
    char person[ENROLL_NAME_LEN * FACE_ID_SAVE_NUMBER];
    msg.data().substring(7).toCharArray(person, sizeof(person));
    delete_face_id_in_flash_with_name(&st_face_list, person);
    send_face_list(client); // reset faces in the browser
  }
  if (msg.data() == "delete_all") {
    delete_all_faces(client);
  }
}

void send_open_door(WebsocketsClient &client) {
  client.send("door_open");
 
}

void Open_Door()
{
   if (digitalRead(relay_pin) == LOW)
   {
    digitalWrite(relay_pin, HIGH); //close (energise) relay so door unlocks
    Serial.println("Door Unlocked");
    door_opened_millis = millis(); // time relay closed and door opened
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();

  
  pinMode(relay_pin, OUTPUT);
  digitalWrite(relay_pin, LOW);
  pinMode(LEDPIN,OUTPUT);
  digitalWrite(LEDPIN,HIGH);
  delay(200);
  digitalWrite(LEDPIN,LOW);
  StartCamera();
  StartWifi();

  digitalWrite(LEDPIN,HIGH);
  delay(500);
  digitalWrite(LEDPIN,LOW);
  delay(500);
  digitalWrite(LEDPIN,HIGH);
  delay(500);
  digitalWrite(LEDPIN,LOW);

  g_state = START_RECOGNITION;  // Auto start face recognition
}


WebsocketsClient* client = nullptr;

void loop() {
	
	if(millis()-door_opened_millis>interval)
	{
		  if (digitalRead(relay_pin) ==  HIGH)
		   {
			digitalWrite(relay_pin, LOW);
		   }
	}
	
  // Accept a new WebSocket client if any connects
  if (socket_server.poll()) 
  {
    WebsocketsClient newClient = socket_server.accept();
    client = new WebsocketsClient(newClient);
    client->onMessage(handle_message);
    send_face_list(*client);
    client->send("STREAMING");
  }

  fb = esp_camera_fb_get();
  if (!fb) return;

  dl_matrix3du_t* image_matrix = dl_matrix3du_alloc(1, 320, 240, 3);
  http_img_process_result out_res = {0};
  out_res.image = image_matrix->item;

  fmt2rgb888(fb->buf, fb->len, fb->format, out_res.image);
  out_res.net_boxes = face_detect(image_matrix, &mtmn_config);

  if (out_res.net_boxes) {
    Serial.println("FACE DETECTED");
    if (client && client->available()) client->send("FACE DETECTED");

    if (align_face(out_res.net_boxes, image_matrix, aligned_face) == ESP_OK) {
      out_res.face_id = get_face_id(aligned_face);

      if (g_state == START_RECOGNITION && st_face_list.count > 0) {
        face_id_node* f = recognize_face_with_name(&st_face_list, out_res.face_id);
        if (f) {
          Serial.printf("FACE RECOGNIZED: %s\n", f->id_name);
          Open_Door();
          if (client && client->available()) client->send("DOOR OPEN FOR " + String(f->id_name));
          if (client && client->available()) send_open_door(*client);
        } else {
          Serial.println("FACE NOT RECOGNIZED");
          if (client && client->available()) client->send("FACE NOT RECOGNISED");
        }
      }

      if (g_state == START_ENROLL) {
        int left_sample_face = do_enrollment(&st_face_list, out_res.face_id);
        delay(500);  // Delay to avoid capturing too many frames too quickly
        char msg[64];
        sprintf(msg, "SAMPLE NUMBER %d FOR %s", ENROLL_CONFIRM_TIMES - left_sample_face, st_name.enroll_name);
        Serial.println(msg);
        if (client && client->available()) client->send(msg);

        if (left_sample_face == 0) {
          g_state = START_STREAM;
          char captured[64];
          sprintf(captured, "FACE CAPTURED FOR %s", st_name.enroll_name);
          Serial.println(captured);
          if (client && client->available()) client->send(captured);
          send_face_list(*client);
        }
      }

      dl_matrix3d_free(out_res.face_id);
    }
  } else {
    Serial.println("NO FACE DETECTED");
    if (client && client->available()) client->send("NO FACE DETECTED");
  }

  // Optional: send MJPEG if client connected
  if (client && client->available()) {
    client->sendBinary((const char *)fb->buf, fb->len);
    client->poll();
  }

  esp_camera_fb_return(fb);
  fb = NULL;
  dl_matrix3du_free(image_matrix);
}

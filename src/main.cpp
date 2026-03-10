#include <RadioLib.h>
#include <SPI.h>

// --- PIN DEFINITIONS (Heltec Wireless Tracker) ---
#define VEXT_PIN 3
#define RADIO_NSS 8
#define RADIO_DIO1 14
#define RADIO_NRST 12
#define RADIO_BUSY 13
#define SCK_PIN 9
#define MISO_PIN 11
#define MOSI_PIN 10

SX1262 radio = new Module(RADIO_NSS, RADIO_DIO1, RADIO_NRST, RADIO_BUSY);
LoRaWANNode node(&radio, &EU868);

// --- TUE CHIAVI AGGIORNATE DA TTN ---
uint32_t devAddr = 0x260B4F3E;
uint8_t nwkSKey[] = { 0x44, 0xA3, 0xB7, 0xF7, 0xA3, 0x2A, 0x4E, 0xA5, 0xF2, 0x25, 0x4F, 0xB3, 0x81, 0x68, 0xFF, 0xF5 };
uint8_t appSKey[] = { 0x15, 0xAD, 0x53, 0xA0, 0x5E, 0x6D, 0xC6, 0xAF, 0x3D, 0x0B, 0x17, 0x5F, 0x02, 0x8F, 0x0D, 0x24 };

void setup() {
  Serial.begin(115200);
  delay(2000); 
  Serial.println(F("\n--- Heltec Tracker ABP (TTN Keys) ---"));

  // 1. Accensione Radio
  pinMode(VEXT_PIN, OUTPUT);
  digitalWrite(VEXT_PIN, LOW); 
  delay(500);

  // 2. Inizializzazione SPI e Radio
  SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN, RADIO_NSS);
  
  Serial.print(F("[Radio] Inizializzazione ... "));
  int state = radio.begin();
  if (state == RADIOLIB_ERR_NONE) {
    Serial.println(F("successo!"));
  } else {
    Serial.print(F("errore: "));
    Serial.println(state);
    while (true); 
  }

  // 3. Inizializzazione LoRaWAN ABP
  Serial.print(F("[LoRaWAN] Attivazione ABP ... "));
  // Usiamo nwkSKey per FNwkSIntKey, SNwkSIntKey e NwkSEncKey (Standard LoRaWAN 1.0.3)
  node.beginABP(devAddr, nwkSKey, nwkSKey, nwkSKey, appSKey);
  Serial.println(F("fatto!"));

  // 4. Sblocco canali per evitare errore -1101
  // Questo forza la libreria a non aspettare il duty cycle per il primo invio di test
  node.setDutyCycle(false); 
}

void loop() {
  Serial.print(F("[LoRaWAN] Invio pacchetto ... "));
  
  // Dati di test: 01 02 03 04
  uint8_t payload[] = { 0x01, 0x02, 0x03, 0x04 };
  
  // Invio (porta 10)
  int state = node.sendReceive(payload, sizeof(payload), 10);

  if (state == RADIOLIB_ERR_NONE) {
    Serial.println(F("OK (Ricevuto Ack/Downlink)"));
  } else if (state == RADIOLIB_ERR_RX_TIMEOUT) {
    // In ABP è il risultato sperato: significa che il pacchetto è partito correttamente
    Serial.println(F("OK (Inviato correttamente)"));
  } else {
    Serial.print(F("Errore invio: "));
    Serial.println(state);
  }

  // Attendi 2 minuti per non saturare la rete
  Serial.println(F("[Sistema] Pausa 120s..."));
  delay(120000);
}
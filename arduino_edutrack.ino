// ============================================================
//  EduTrack — Code Arduino
//  Capteurs IR pour comptage entrées/sorties
//  Communication HTTP vers serveur PHP (via ESP8266/WiFi)
//  Matériel : Arduino Uno + Module ESP8266 (ou Mega + Shield)
// ============================================================

#include <SoftwareSerial.h>

// ── Broches des capteurs infrarouges ────────────────────────
#define SENSOR_ENTREE  2   // Capteur IR côté entrée (barrière)
#define SENSOR_SORTIE  3   // Capteur IR côté sortie (barrière)
#define LED_STATUS     13  // LED verte = connexion OK
#define LED_ALERT      12  // LED rouge = salle presque pleine

// ── Communication série avec ESP8266 ────────────────────────
SoftwareSerial esp(10, 11); // RX=10, TX=11

// ── Configuration WiFi & serveur ────────────────────────────
const String SSID    = "NOM_WIFI";
const String PASSWD  = "MOT_DE_PASSE";
const String SERVER  = "192.168.1.100"; // IP du serveur PHP
const int    PORT    = 80;
const String BASE    = "/edutrack/index.php";

// ── Variables d'état ─────────────────────────────────────────
int  compteur       = 0;
bool sensorEntreeDernier = HIGH;
bool sensorSortieDernier = HIGH;
unsigned long dernierAffichage = 0;
const int DEBOUNCE_MS = 300; // anti-rebond 300ms

// ── Initialisation ───────────────────────────────────────────
void setup() {
  Serial.begin(9600);
  esp.begin(9600);

  pinMode(SENSOR_ENTREE, INPUT_PULLUP);
  pinMode(SENSOR_SORTIE, INPUT_PULLUP);
  pinMode(LED_STATUS,    OUTPUT);
  pinMode(LED_ALERT,     OUTPUT);

  Serial.println("=== EduTrack v1.0 ===");
  Serial.println("Connexion WiFi...");

  connecterWiFi();

  // Récupérer le compteur actuel depuis le serveur
  compteur = getCompteurServeur();
  Serial.print("Compteur chargé : ");
  Serial.println(compteur);
}

// ── Boucle principale ────────────────────────────────────────
void loop() {
  bool entree = digitalRead(SENSOR_ENTREE);
  bool sortie = digitalRead(SENSOR_SORTIE);

  // ── Détection entrée (front descendant = objet détecté) ──
  if (entree == LOW && sensorEntreeDernier == HIGH) {
    delay(DEBOUNCE_MS);
    if (digitalRead(SENSOR_ENTREE) == LOW) {
      compteur++;
      Serial.print("[ENTRÉE] Compteur : ");
      Serial.println(compteur);
      envoyerAction("add");
      clignote(LED_STATUS, 2);
    }
  }

  // ── Détection sortie ─────────────────────────────────────
  if (sortie == LOW && sensorSortieDernier == HIGH) {
    delay(DEBOUNCE_MS);
    if (digitalRead(SENSOR_SORTIE) == LOW && compteur > 0) {
      compteur--;
      Serial.print("[SORTIE] Compteur : ");
      Serial.println(compteur);
      envoyerAction("sub");
      clignote(LED_STATUS, 1);
    }
  }

  sensorEntreeDernier = entree;
  sensorSortieDernier = sortie;

  // ── LED alerte si salle presque pleine (>90%) ────────────
  digitalWrite(LED_ALERT, compteur >= 450 ? HIGH : LOW);

  // ── Affichage série toutes les 5s ────────────────────────
  if (millis() - dernierAffichage > 5000) {
    Serial.print("[STATUS] Élèves: ");
    Serial.println(compteur);
    dernierAffichage = millis();
  }
}

// ── Connexion au WiFi via AT commands ───────────────────────
void connecterWiFi() {
  envoyerAT("AT+RST", 2000);
  envoyerAT("AT+CWMODE=1", 1000);
  String cmd = "AT+CWJAP=\"" + SSID + "\",\"" + PASSWD + "\"";
  envoyerAT(cmd, 8000);

  if (esp.find("OK")) {
    Serial.println("WiFi connecté !");
    digitalWrite(LED_STATUS, HIGH);
  } else {
    Serial.println("Erreur WiFi — mode hors-ligne");
  }
}

// ── Envoyer une action au serveur PHP ───────────────────────
void envoyerAction(String action) {
  String url = BASE + "?action=" + action;
  String req = "GET " + url + " HTTP/1.1\r\n"
             + "Host: " + SERVER + "\r\n"
             + "Connection: close\r\n\r\n";

  String cmd = "AT+CIPSTART=\"TCP\",\"" + SERVER + "\"," + String(PORT);
  envoyerAT(cmd, 3000);

  String sendCmd = "AT+CIPSEND=" + String(req.length());
  envoyerAT(sendCmd, 1000);

  esp.print(req);
  delay(1500);

  String reponse = "";
  while (esp.available()) reponse += (char)esp.read();

  if (reponse.indexOf("\"ok\":true") != -1) {
    Serial.println("[OK] Serveur mis à jour");
  } else {
    Serial.println("[WARN] Pas de réponse serveur");
  }

  envoyerAT("AT+CIPCLOSE", 500);
}

// ── Récupérer le compteur depuis le serveur ─────────────────
int getCompteurServeur() {
  String url = BASE + "?action=get";
  String req = "GET " + url + " HTTP/1.1\r\nHost: " + SERVER + "\r\nConnection: close\r\n\r\n";

  String cmd = "AT+CIPSTART=\"TCP\",\"" + SERVER + "\"," + String(PORT);
  envoyerAT(cmd, 3000);
  String send = "AT+CIPSEND=" + String(req.length());
  envoyerAT(send, 1000);
  esp.print(req);
  delay(2000);

  String reponse = "";
  while (esp.available()) reponse += (char)esp.read();
  envoyerAT("AT+CIPCLOSE", 500);

  int idx = reponse.indexOf("\"count\":");
  if (idx != -1) {
    String part = reponse.substring(idx + 8);
    return part.toInt();
  }
  return 0;
}

// ── Envoyer une commande AT à l'ESP8266 ─────────────────────
void envoyerAT(String cmd, int timeout) {
  esp.println(cmd);
  long t = millis();
  while (millis() - t < timeout) {
    while (esp.available()) Serial.write(esp.read());
  }
}

// ── Faire clignoter une LED n fois ──────────────────────────
void clignote(int pin, int n) {
  for (int i = 0; i < n; i++) {
    digitalWrite(pin, HIGH); delay(100);
    digitalWrite(pin, LOW);  delay(100);
  }
}

import serial
from serial.tools import list_ports
import tkinter as tk
from tkinter import ttk, scrolledtext
import time

# ================= CONFIGURATION =================
BAUD_RATE = 115200
SERIAL_PORT = '/dev/ttyUSB0'   # ← Modifier selon ton ordinateur

ser = None

# ================= FONCTIONS =================

def lister_ports():
    ports = [port.device for port in list_ports.comports()]

    # Trier : ttyUSB en premier, puis le reste
    ports_sorted = sorted(ports, key=lambda p: (not p.startswith("/dev/ttyUSB"), p))

    return ports_sorted


def connecter_port():
    global ser
    port = port_var.get()
    try:
        if ser and ser.is_open:
            ser.close()
        ser = serial.Serial(port, BAUD_RATE, timeout=1)
        time.sleep(2)
        log(f"✅ Connecté sur {port}")
    except Exception as e:
        log(f"❌ Erreur connexion : {e}")


def rafraichir_ports():
    ports = lister_ports()
    port_combo['values'] = ports
    if ports:
        port_combo.current(0)


def envoyer_commande(cmd: str):
    if ser and ser.is_open:
        ser.write((cmd + '\n').encode('utf-8'))
        log(f"→ {cmd}")
    else:
        log("❌ Port série non connecté !")


def lire_reponse():
    if not (ser and ser.is_open):
        return
    time.sleep(0.6)
    while ser.in_waiting:
        try:
            line = ser.readline().decode('utf-8').strip()
            if line:
                log(line)
        except:
            pass


def log(message: str):
    text_log.insert(tk.END, message + "\n")
    text_log.see(tk.END)


# ====================== COMMANDES ======================

def position_dark():      envoyer_commande('0'); lire_reponse()
def position_lumiere():   envoyer_commande('1'); lire_reponse()
def position_attente():   envoyer_commande('2'); lire_reponse()
def position_capteur():   envoyer_commande('3'); lire_reponse()
def position_ejection():  envoyer_commande('4'); lire_reponse()

def lecture_capteur():    envoyer_commande('r'); lire_reponse()
def affichage_valeurs():  envoyer_commande('p'); lire_reponse()
def calibration_obscurite(): envoyer_commande('d'); lire_reponse()
def calibration_lumiere():   envoyer_commande('l'); lire_reponse()
def mode_auto():          envoyer_commande('a'); lire_reponse()
def mode_manuel():        envoyer_commande('m'); lire_reponse()
def affichage_help():        envoyer_commande('h'); lire_reponse()

def lancer_mesure():
    envoyer_commande('p')
    lire_reponse()

def envoyer_couleur():
    couleur = couleur_var.get()
    mapping = {
        "Vert": 'V',
        "Orange": "O",
        "Blanc": "B",
        "Jaune": "J",
        "Marron": "M"
    }

    if couleur in mapping:
        cmd = mapping[couleur]
        envoyer_commande(cmd)
        lire_reponse()
    else:
        log("❌ Couleur inconnue")

# ================= INTERFACE GRAPHIQUE =================
root = tk.Tk()
root.title("Trieur de Perles - Contrôle")
root.geometry("900x780")
root.configure(bg='#f0f0f0')

# Style moderne
style = ttk.Style()
style.theme_use('clam')

style.configure('TButton', font=('Segoe UI', 10), padding=6)
style.configure('Accent.TButton', font=('Segoe UI', 10, 'bold'), padding=8)

main_frame = ttk.Frame(root, padding=15)
main_frame.pack(fill=tk.BOTH, expand=True)

ttk.Label(main_frame, text="Trieur de Perles",
          font=("Segoe UI", 18, "bold")).pack(pady=(0, 20))

# === Port Série ===
# === Connexion + Tri Couleur ===
top_frame = ttk.LabelFrame(main_frame, text=" Connexion & Tri ", padding=10)
top_frame.pack(fill=tk.X, pady=8)

# Ligne 0
ttk.Label(top_frame, text="Port série :").grid(row=0, column=0, padx=5, pady=5, sticky="w")

port_var = tk.StringVar()
port_combo = ttk.Combobox(top_frame, textvariable=port_var, width=18)
port_combo.grid(row=0, column=1, padx=5, pady=5)

ttk.Button(top_frame, text="Connecter", command=connecter_port)\
    .grid(row=0, column=2, padx=5, pady=5)

ttk.Button(top_frame, text="🔄", width=3, command=rafraichir_ports)\
    .grid(row=0, column=3, padx=5, pady=5)

# Séparateur visuel (colonne vide)
ttk.Label(top_frame, text="   ").grid(row=0, column=4)

# Couleur
def on_couleur_change(event):
    envoyer_couleur()

ttk.Label(top_frame, text="Couleur :").grid(row=0, column=5, padx=5, pady=5, sticky="e")

couleur_var = tk.StringVar()
color_combo = ttk.Combobox(
    top_frame,
    textvariable=couleur_var,
    values=["Vert", "Orange", "Blanc", "Jaune", "Marron"],
    state="readonly",
    width=12
)
color_combo.bind("<<ComboboxSelected>>", on_couleur_change)

color_combo.grid(row=0, column=6, padx=5, pady=5)
color_combo.current(0)

# ttk.Button(top_frame, text="Envoyer", command=envoyer_couleur)\
#     .grid(row=0, column=7, padx=5, pady=5)

# Responsive (important)
top_frame.columnconfigure(1, weight=1)
top_frame.columnconfigure(6, weight=1)

# Rafraîchissement initial
ports_disponibles = lister_ports()
port_combo['values'] = ports_disponibles
if ports_disponibles:
    port_combo.current(0)

# ====================== POSITIONS ======================
pos_frame = ttk.LabelFrame(main_frame, text=" Positions du Mécanisme ", padding=12)
pos_frame.pack(fill=tk.X, pady=10)

default_padx = 6

ttk.Button(pos_frame, text="0 - 🌑 Obscurité", style='Accent.TButton',
           command=position_dark).grid(row=0, column=0, padx=default_padx, pady=8, sticky="ew")

ttk.Button(pos_frame, text="1 - 💡 Lumière", style='Accent.TButton',
           command=position_lumiere).grid(row=0, column=1, padx=default_padx, pady=8, sticky="ew")

ttk.Button(pos_frame, text="2 - 🕓 Attente", style='Accent.TButton',
           command=position_attente).grid(row=0, column=2, padx=default_padx, pady=8, sticky="ew")

ttk.Button(pos_frame, text="3 - 🤖 Capteur", style='Accent.TButton',
           command=position_capteur).grid(row=0, column=3, padx=default_padx, pady=8, sticky="ew")

ttk.Button(pos_frame, text="4 - 🚀 Éjection", style='Accent.TButton',
           command=position_ejection).grid(row=0, column=4, padx=default_padx, pady=8, sticky="ew")

for i in range(5):
    pos_frame.columnconfigure(i, weight=1)

# ====================== COMMANDES & CALIBRATION ======================
cmd_frame = ttk.LabelFrame(main_frame, text=" Commandes & Calibration ", padding=12)
cmd_frame.pack(fill=tk.X, pady=10)

ttk.Button(cmd_frame, text="r - 📡 Lecture Capteur", command=lecture_capteur)\
    .grid(row=0, column=0, padx=8, pady=6, sticky="ew")

ttk.Button(cmd_frame, text="p - 📊 Affichage Valeurs", command=affichage_valeurs)\
    .grid(row=0, column=1, padx=8, pady=6, sticky="ew")

ttk.Button(cmd_frame, text="d - 🌙 Cal. Obscurité", command=calibration_obscurite)\
    .grid(row=1, column=0, padx=8, pady=6, sticky="ew")

ttk.Button(cmd_frame, text="l - 💡 Cal. Lumière", command=calibration_lumiere)\
    .grid(row=1, column=1, padx=8, pady=6, sticky="ew")

ttk.Button(cmd_frame, text="a - 🤖 Mode Auto", command=mode_auto)\
    .grid(row=2, column=0, padx=8, pady=6, sticky="ew")

ttk.Button(cmd_frame, text="m - 👤 Mode Manuel", command=mode_manuel)\
    .grid(row=2, column=1, padx=8, pady=6, sticky="ew")


for i in range(2):
    cmd_frame.columnconfigure(i, weight=1)


# # ====================== TRI PAR COULEUR ======================
# color_frame = ttk.LabelFrame(main_frame, text=" Tri manuel par couleur ", padding=10)
# color_frame.pack(fill=tk.X, pady=10)

# ttk.Label(color_frame, text="Couleur :").pack(side=tk.LEFT, padx=5)

# couleur_var = tk.StringVar()
# color_combo = ttk.Combobox(
#     color_frame,
#     textvariable=couleur_var,
#     values=["Vert", "Orange", "Blanc", "Jaune", "Marron"],
#     state="readonly",
#     width=12
# )
# color_combo.pack(side=tk.LEFT, padx=5)
# color_combo.current(0)

# ttk.Button(color_frame, text="Envoyer", command=envoyer_couleur)\
#     .pack(side=tk.LEFT, padx=10)

# ====================== MESURE ======================
ttk.Button(main_frame, text="🎯 LANCER MESURE", style='Accent.TButton',
           command=lancer_mesure).pack(pady=20, ipadx=20, ipady=8)

# ====================== LOGS ======================
ttk.Label(main_frame, text="Journal des opérations :",
          font=("Segoe UI", 10, "bold")).pack(anchor="w", pady=(10,5))

text_log = scrolledtext.ScrolledText(main_frame, height=16, font=("Consolas", 10), bg="#1e1e1e", fg="#00ff9d")
text_log.pack(fill=tk.BOTH, expand=True)

ttk.Button(main_frame, text="Lire réponses série", command=lire_reponse).pack(pady=8)

# ================= RACCOURCIS CLAVIER =================
def on_key_press(event):
    if event.char == '0': position_dark()
    elif event.char == '1': position_lumiere()
    elif event.char == '2': position_attente()
    elif event.char == '3': position_capteur()
    elif event.char == '4': position_ejection()
    elif event.char.lower() == 'r': lecture_capteur()
    elif event.char.lower() == 'p': affichage_valeurs()
    elif event.char.lower() == 'd': calibration_obscurite()
    elif event.char.lower() == 'l': calibration_lumiere()
    elif event.char.lower() == 'a': mode_auto()
    elif event.char.lower() == 'm': mode_manuel()

root.bind('<Key>', on_key_press)

# ================= LANCEMENT =================
if ser is None:
    log("⚠️ ATTENTION : Connexion série échouée au démarrage")
else:
    log("✅ Interface prête - Appuyez sur les boutons ou utilisez les raccourcis clavier")

log("Raccourcis disponibles : 0,1,2,3,4, r, p, d, l, a, m")

root.mainloop()

# Fermeture propre
if ser and ser.is_open:
    ser.close()
"""
    This file is used to store translations for the Daikin Rotex CAN component.
    Language: Italian (strict) - terminology aligned with the official Daikin
    RoCon HP operation/installation manuals (manuals/it/).

    Differences vs. the classic "it" translation (kept for backward
    compatibility): operating states and error texts follow the manual
    (error texts: tab. 8-2 of the installation manual, "Componente" and
    "Segnalazione" columns); notable changes are commented below.
"""

translations_it_strict = {
    "heating": "Riscaldare",                          # manual operating-state label (was "Riscaldamento")
    "cooling": "Raffreddare",                         # manual operating-state label, like Riscaldare/Ridurre
    "standby": "Standby",
    "hot_water_production": "Approntamento Acqua Calda",  # manual state (was "Produzione di Acqua Calda")
    "defrosting": "Sbrinamento",
    "optimized_defrosting": "Sbrinamento Ottimizzato",
    "temperature_antifreeze": "Temperatura Antigelo",
    "off": "Spento",
    "on": "Acceso",
    "night_only": "Solo di Notte",
    "monday": "Lunedì",
    "tuesday": "Martedì",
    "wednesday": "Mercoledì",
    "thursday": "Giovedì",
    "friday": "Venerdì",
    "saturday": "Sabato",
    "sunday": "Domenica",
    "mo_to_su": "Lunedì a Domenica",
    "lowering": "Ridurre",                             # manual operating-state label (was "Abbassamento")
    "summer": "Estate",
    "automatic_1": "Automatico 1",
    "automatic_2": "Automatico 2",
    "weather_dependent": "In Base al Clima",          # manual [HC Function] = 0: "in base al clima"
    "sg_mode_1": "Modalità SG 1",
    "sg_mode_2": "Modalità SG 2",
    "fixed": "Fisso",
    "no_additional_heat_generator": "Nessun Generatore di Calore Aggiuntivo",
    "optional_backup_heater": "Backup-Heater Opzionale",
    "wez_for_hot_water_and_heating": "WEZ per Acqua Calda e Riscaldamento",
    "wez1_for_hot_water_wez2_for_heating": "WEZ1 per Acqua Calda - WEZ2 per Riscaldamento",
    "err_0": "Nessun Errore",
    "err_E9001": "E9001 Sonda Temperatura Ritorno",
    "err_E9002": "E9002 Sonda Temperatura Mandata",
    "err_E9003": "E9003 Errore Funzione Antigelo",
    "err_E9004": "E9004 Errore Portata",
    "err_E9005": "E9005 Temperatura Mandata tV,BH > 75 °C",  # manual: flow temperature too high, not a sensor fault
    "err_E9006": "E9006 Temperatura Mandata tV,BH > 65 °C",  # manual: flow temperature too high, not a sensor fault
    "err_E9007": "E9007 Scheda A1P Difettosa",
    "err_E9008": "E9008 Temperatura Refrigerante Fuori dall'Intervallo Valido",
    "err_E9009": "E9009 Errore STB Backup-Heater",
    "err_E9010": "E9010 Ponticello Scheda A1P Mancante",  # manual: X21A jumper on A1P missing (was "Errore STB")
    "err_E9011": "E9011 Sensore di Portata FLS Guasto",
    "err_E9012": "E9012 Errore Sonda Temperatura Mandata",
    "err_E9013": "E9013 Scheda Principale Pompa di Calore Esterna Difettosa",
    "err_E9014": "E9014 Pressione Refrigerante Alta",
    "err_E9015": "E9015 Pressione Refrigerante Bassa",
    "err_E9016": "E9016 Relè Sovraccarico Compressore",
    "err_E9017": "E9017 Ventilatore Bloccato",
    "err_E9018": "E9018 Valvola di Espansione Elettronica",
    "err_E9019": "E9019 Temperatura Acqua Calda > 85°C",
    "err_E9020": "E9020 Temperatura Gas di Scarico Troppo Alta",  # manual: R2T discharge gas temperature too high
    "err_E9021": "E9021 Sistema HPS",
    "err_E9022": "E9022 Errore Sonda Temperatura Esterna",  # manual: outdoor sensor R1T (was "Ambiente")
    "err_E9023": "E9023 Errore Sonda Termica del Bollitore",
    "err_E9024": "E9024 Sensore di Pressione",
    "err_E9025": "E9025 Errore Sensore di Ritorno",
    "err_E9026": "E9026 Sonda Temperatura di Aspirazione",  # manual: suction temperature sensor R3T
    "err_E9027": "E9027 Sonda Scambiatore a Lamelle (Sbrinamento)",
    "err_E9028": "E9028 Sonda Temperatura Scambiatore a Lamelle",
    "err_E9029": "E9029 Errore Sonda Lato Liquido Pompa di Calore Esterna",
    "err_E9030": "E9030 Difetto Elettrico",
    "err_E9031": "E9031 Difetto Elettrico",
    "err_E9032": "E9032 Difetto Elettrico",
    "err_E9033": "E9033 Difetto Elettrico",
    "err_E9034": "E9034 Difetto Elettrico",
    "err_E9035": "E9035 Scheda Inverter Pompa di Calore Esterna Difettosa",
    "err_E9036": "E9036 Difetto Elettrico",
    "err_E9037": "E9037 Errata Impostazione Potenza",
    "err_E9038": "E9038 Perdita di Refrigerante",
    "err_E9039": "E9039 Sotto/Sovratensione",
    "err_E9041": "E9041 Errore di Comunicazione",
    "err_E9042": "E9042 Errore di Comunicazione",
    "err_E9043": "E9043 Errore di Comunicazione",
    "err_E9044": "E9044 Errore di Comunicazione",
    "err_E75": "E75 Errore Sonda di Temperatura Esterna",  # manual: outdoor sensor RoCon OT1 (was "Ambiente")
    "err_E76": "E76 Errore Sonda Termica del Bollitore",
    "err_E81": "E81 Errore EEPROM Scheda RoCon BM1",  # manual: parameter store in EEPROM faulty
    "err_E88": "E88 Errore di Comunicazione RoCon BM1",
    "err_E91": "E91 ID Bus Modulo CAN Duplicato",
    "err_E128": "E128 Errore Sonda Temperatura Ritorno",
    "err_E129": "E129 Errore Sensore di Pressione",
    "err_E198": "E198 Misurazione della Portata Non Plausibile",
    "err_E200": "E200 Errore di Comunicazione",
    "err_E8005": "E8005 Pressione dell'Acqua Insufficiente nell'Impianto di Riscaldamento",
    "err_E8100": "E8100 Comunicazione",
    "err_E9000": "E9000 Messaggio Interno Temporaneo",
    "err_W8006": "W8006 Avvertenza Perdita di Pressione",
    "err_W8007": "W8007 Pressione dell'Acqua in Impianto di Riscaldamento Troppo Alta",
    "defect": "Malfunzionamento",
    "sgn_normal_mode": "SGN - Modalità Normale",
    "sg1_hot_water_and_heating_off": "SG1 - Acqua Calda e Riscaldamento Spenti",
    "sg2_hot_water_and_heating_plus_5c": "SG2 - Acqua Calda e Riscaldamento +5°C",
    "sg3_hot_water_70c": "SG3 - Acqua Calda 70°C",
    "low_temperature_spread": "Bassa differenza di temperatura",
    "missing_flow": "Assenza di circolazione",
    "low": "Basso",
    "normal": "Normale",
    "good": "Buono",
    "very_good": "Ottimo"
}

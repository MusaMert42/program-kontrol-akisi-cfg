#include <stdio.h>

int paket_denetle(int komut_kodu, int paket_boyutu, int yetki_seviyesi, int risk_puani) {
    int durum_kodu = 0;
    int gecersiz_adim = 0;

    if (paket_boyutu <= 0 || yetki_seviyesi < 1) {
        return -1;
    }

    for (int katman = 1; katman <= 5; katman++) {
        if (katman == 3) {
            continue;
        }

        if ((paket_boyutu + katman) % 4 == 0) {
            gecersiz_adim++;
        }

        if (gecersiz_adim >= 2) {
            durum_kodu = -2;
            break;
        }
    }

    if (durum_kodu == -2) {
        return durum_kodu;
    }


    if (risk_puani > 80) {
        durum_kodu = 300;
    } else if (risk_puani >= 40) {
        durum_kodu = 200;
    } else {
        durum_kodu = 100;
    }

    switch (komut_kodu) {
        case 1:
            durum_kodu += 1;
            break;
        case 2:
            durum_kodu += 2;
            break;
        case 3:
            durum_kodu += 3;
            break;
        case 4:
            durum_kodu += 4;
            break;
        default:
            durum_kodu = -99;
            break;
    }

    return durum_kodu;
}

int main() {
    int sonuc1 = paket_denetle(2, 64, 2, 25);
    int sonuc2 = paket_denetle(1, 0, 2, 10);
    int sonuc3 = paket_denetle(3, 15, 3, 85);

    printf("Senaryo 1 (Normal): %d\n", sonuc1);
    printf("Senaryo 2 (Gecersiz Boyut): %d\n", sonuc2);
    printf("Senaryo 3 (Hata Esigi): %d\n", sonuc3);

    return 0;
}
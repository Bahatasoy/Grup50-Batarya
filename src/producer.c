#include "pist.h"
#include "kayit.h"
#include "common/utils.h"

static atomic_long son_no;      // iki teknisyen aynı numarayı vermesin diye ortak ve atomic

// Üretici iş parçacığı
void *teknisyen(void *arg)
{
    Gorevli *g = arg;
    Batarya b = {0};

    while (1) {
        uyu_ms(g->sure);
        if (sure_bitti)
            break;

        b.no = ++son_no;
        kayda_yaz(g->ad, "%ld numaralı bataryayı üretti", b.no);
        g->yaptigi++;
        g->yaptigi_no += b.no;

        // pist doluysa batarya_koy içinde bekliyor
        if (!batarya_koy(g, g->hedef, b)) {
            g->elde = 1;
            g->elde_no = b.no;
            break;
        }
    }
    return NULL;
}

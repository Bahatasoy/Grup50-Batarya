#include "pist.h"
#include "kayit.h"
#include "common/utils.h"

// Tüketici iş parçacığı. Hedefi varsa (B>C3>A gibi) bataryayı tüketmez,
// öbür piste koyar.
void *drone(void *arg)
{
    Gorevli *g = arg;
    Batarya b;

    while (!sure_bitti) {
        // pist boşsa batarya_al içinde bekliyor
        if (!batarya_al(g, g->kaynak, &b))
            break;
        uyu_ms(g->sure);

        if (g->hedef == NULL) {
            kayda_yaz(g->ad, "%ld numaralı bataryayı tüketti", b.no);
        } else {
            b.tur++;
            if (!batarya_koy(g, g->hedef, b)) {
                g->elde = 1;
                g->elde_no = b.no;
                break;
            }
        }
        g->yaptigi++;
        g->yaptigi_no += b.no;
        g->tur_toplam += b.tur;
    }
    return NULL;
}

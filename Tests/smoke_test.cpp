#include "kit.h"
int main(int, char** a) { Kit k(a); Town& t = *k.tp; k.clear(15.5); Foe& f = t.Spawn(Breed::Walker, k.around(k.street, 6)); Go(t, 3); Say(f.hp > 0, "жив"); puts(bad ? "ИТОГ: есть ошибки" : "ИТОГ: всё прошло"); return bad != 0; }

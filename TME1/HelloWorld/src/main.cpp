#include <iostream>

// Le problème avec le if c'est que on boucle jusqu'à 0 et donc le on va déborder ver l'entier le plus grand 
// de size_t qui est i == 18446744073709551615

int main() {
    int tab[10];

    for (int i = 0; i<10;++i) tab[i] = i;
    for (int i = 0; i<10;++i) std::cout << tab[i] << ' ';
    std::cout << std::endl;

    for (size_t i=9; i >= 1 ; i--) {
            if (tab[i] - tab[i-1] != 1) {
            std::cout << "probleme !";
        }
    }

    return 0;

}
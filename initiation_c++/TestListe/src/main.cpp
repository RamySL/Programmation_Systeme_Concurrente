#include "List.h"
#include <string>
#include <iostream>
#include <cstring>

int main () {

	std::string abc = "abc";
	char * str = new char [4];
	str[0] = 'a';
	str[1] = 'b';
	str[2] = 'c';
	//FAUTE: manque de char de fin de chaine
	str[3] = '\0';
	size_t i = 0;
	// RQ: strcmp rend 0 quand c'est égale
	if (!strcmp (str, abc.c_str())) {
		std::cout << "Equal !" << std::endl;
	}

	pr::List list;
	list.push_front(abc);
	list.push_front(abc);

	std::cout << "Liste : " << list << std::endl;
	std::cout << "Taille : " << list.size() << std::endl;

	// Affiche à l'envers
	// FAUTE: la comparaison >=0 pour un entier non signé est toujours vrai
	for (i= list.size(); i > 0 ; i--) {
		std::cout << "elt " << i-1 << ": " << list[i-1] << std::endl;
	}
	
	// liberer les char de la chaine
	//FAUTE: utilisation de delete cp alors que cp n'a pas était alloué manuellement avec new
	//for (char *cp = str ; *cp ; cp++) {
	//	delete cp;
	//}

	// FAUTE: pour liberer un tableau il faut delete[], pas delete
	delete[] str;
	
}

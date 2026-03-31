//FAUTE manque d'include
#include "List.h"

namespace pr {

// ******************* Chainon
Chainon::Chainon (const std::string & data, Chainon * next):data(data),next(next) {};

//FAUTE: méthode incorrecte, le len est définis à chaque fois
//localement et il n'ya pas de cas de base
//RQ: la méthode n'est pas terminal
size_t Chainon::length() {
	if (next == nullptr){
		return 1;
	}
	return next->length() + 1;
}

//FAUTE: la méthode n'était pas const
// et le "next->print(os);" était en dehors du if donc il n'yavait pas de cas de base
void Chainon::print (std::ostream & os) const {
	os << data ;
	if (next != nullptr) {
		os << ", ";
		next->print(os);
	}
}

// ******************  List
// FAUTE: la vérification de la validité de l'indice n'a pas été faite
const std::string & List::operator[] (size_t index) const  {
	Chainon * it = tete;
	for (size_t i=0; i < index ; i++) {
		if (it){
			it = it->next;
		}else{
			return nullptr;
		}
	}
	return it->data;
}

void List::push_back (const std::string& val) {
	if (tete == nullptr) {
		tete = new Chainon(val); 
	} else {
		Chainon * fin = tete;
		while (fin->next) {
			fin = fin->next;
		}
		fin->next = new Chainon(val);
	}
}

void List::push_front (const std::string& val) {
	tete = new Chainon(val,tete);
}

//FAUTE: il n'y avait pas le List::
bool List::empty() {
	return tete == nullptr;
}

size_t List::size() const {
	if (tete == nullptr) {
		return 0;
	} else {
		return tete->length();
	}
}
//FAUTE: c'était déclaré en dehors du scope de pr
std::ostream & operator<< (std::ostream & os, const pr::List & vec)
{
	os << "[";
	if (vec.tete != nullptr) {
		vec.tete->print (os) ;
	}
	os << "]";
	return os;
}


} // namespace pr



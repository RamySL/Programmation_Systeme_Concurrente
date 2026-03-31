#include "String.h"

namespace pr
{

// TODO: Implement constructor e.g. using initialization list
String::String (const char *s)
{
  std::cout << "String constructor called for: " << s << std::endl;
  data = newcopy(s);
}

String::String(const String& other)
{
  std::cout << "String constructor called for: " << other << std::endl;
  data = newcopy(other.data);
}

String::String(String&& other) noexcept{
  std::cout << "String move constructor called for: " << other << std::endl;
  data = other.data;
  other.data = nullptr;
}

String& String::operator= (const String& other)
{
  if (this == &other){
    return *this;
  }
  delete[] data;
  data = newcopy(other.data);
  return *this;
}


String::~String ()
{
  std::cout << "String destructor called for: " << (data ? data : "(null)")
      << std::endl;
  delete[] data;
}

// TODO : add other operators and functions
std::ostream& operator <<(std::ostream& os, const String& str){
  return os << str.data;
}

bool operator==(const String& a, const String& b){
  return compare(a.data, b.data) == 0;

}

bool String::operator<(const String& other) const{
  return compare(this->data, other.data) < 0;
}

String operator+(const String& a, const String& b){
  char* n = newcat(a.data,b.data);
  String res(n); // copie
  delete[] n;
  return res;
}

}// namespace pr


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
  data = newcopy(other.data);
}

String& String::operator= (const String& other)
{
  if (this == &other){
    return *this;
  }
  data = newcopy(other.data);
  return *this;
}


String::~String ()
{
  std::cout << "String destructor called for: " << (data ? data : "(null)")
      << std::endl;
  delete data;
}

// TODO : add other operators and functions
std::ostream& operator <<(std::ostream& os, const String& str){
  return os << str.data;
}

}// namespace pr


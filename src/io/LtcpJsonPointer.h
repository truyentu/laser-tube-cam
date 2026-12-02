#pragma once
#include <string>
#include <string_view>

namespace ltc::io {
inline std::string jsonPointerToken(std::string_view value) {
  std::string result;
  for (char c : value) {
    if (c=='~') result+="~0";
    else if (c=='/') result+="~1";
    else result+=c;
  }
  return result;
}
}

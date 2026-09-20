// _onig_error_code_to_format @ 0x1003dd774
const char *__fastcall onig_error_code_to_format(int a1)
{
  const char *result; // x0
  int v2; // w8

  if ( a1 > -401 )
  {
    switch ( a1 )
    {
      case -232:
        result = "invalid callout arg";
        break;
      case -231:
        result = "invalid callout tag name";
        break;
      case -230:
        result = "invalid callout body";
        break;
      case -229:
        result = "undefined callout name";
        break;
      case -228:
        result = "invalid callout name";
        break;
      case -227:
        result = "invalid callout pattern";
        break;
      case -226:
        result = "invalid absent group generator pattern";
        break;
      case -225:
        result = "invalid absent group pattern";
        break;
      case -224:
        result = "invalid if-else syntax";
        break;
      case -223:
        result = "invalid character property name {%n}";
        break;
      case -222:
        result = "group number is too big for capture history";
        break;
      case -221:
        result = "never ending recursion";
        break;
      case -220:
        result = "multiplex definition name <%n> call";
        break;
      case -219:
        result = "multiplex defined name <%n>";
        break;
      case -218:
        result = "undefined group <%n> reference";
        break;
      case -217:
        result = "undefined name <%n> reference";
        break;
      case -216:
        result = "invalid char in group name <%n>";
        break;
      case -215:
        result = "invalid group name <%n>";
        break;
      case -214:
        result = "group name is empty";
        break;
      case -213:
        result = "undefined operator";
        break;
      case -212:
        result = "too long wide-char value";
        break;
      case -211:
      case -199:
      case -198:
      case -197:
      case -196:
      case -195:
      case -194:
      case -193:
      case -192:
      case -191:
      case -190:
      case -189:
      case -188:
      case -187:
      case -186:
      case -185:
      case -184:
      case -183:
      case -182:
      case -181:
      case -180:
      case -179:
      case -178:
      case -177:
      case -176:
      case -175:
      case -174:
      case -173:
      case -172:
      case -171:
      case -170:
      case -169:
      case -168:
      case -167:
      case -166:
      case -165:
      case -164:
      case -163:
      case -162:
      case -161:
      case -160:
      case -159:
      case -158:
      case -157:
      case -156:
      case -155:
      case -154:
      case -153:
      case -152:
      case -151:
      case -150:
      case -149:
      case -148:
      case -147:
      case -146:
      case -145:
      case -144:
      case -143:
      case -142:
      case -141:
      case -140:
      case -139:
      case -138:
      case -137:
      case -136:
      case -135:
      case -134:
      case -133:
      case -132:
      case -131:
      case -130:
      case -129:
      case -128:
      case -127:
      case -126:
      case -125:
      case -124:
      case -107:
        return "undefined error code";
      case -210:
        result = "too many captures";
        break;
      case -209:
        result = "numbered backref/call is not allowed. (use name)";
        break;
      case -208:
        result = "invalid backref number/name";
        break;
      case -207:
        result = "too big backref number";
        break;
      case -206:
        result = "too short multibyte code string";
        break;
      case -205:
        result = "too many multibyte code ranges are specified";
        break;
      case -204:
        result = "mismatch multibyte code length in char-class range";
        break;
      case -203:
        result = "empty range in char class";
        break;
      case -202:
        result = "upper is smaller than lower in repeat range";
        break;
      case -201:
        result = "too big number for repeat range";
        break;
      case -200:
        result = "too big number";
        break;
      case -123:
        result = "invalid repeat range {lower,upper}";
        break;
      case -122:
        result = "invalid pattern in look-behind";
        break;
      case -121:
        result = "invalid POSIX bracket type";
        break;
      case -120:
        result = "invalid group option";
        break;
      case -119:
        result = "undefined group option";
        break;
      case -118:
        result = "end pattern in group";
        break;
      case -117:
        result = "end pattern with unmatched parenthesis";
        break;
      case -116:
        result = "unmatched close parenthesis";
        break;
      case -115:
        result = "nested repeat operator";
        break;
      case -114:
        result = "target of repeat operator is invalid";
        break;
      case -113:
        result = "target of repeat operator is not specified";
        break;
      case -112:
        result = "unmatched range specifier in char-class";
        break;
      case -111:
        result = "char-class value at start of range";
        break;
      case -110:
        result = "char-class value at end of range";
        break;
      case -109:
        result = "invalid control-code syntax";
        break;
      case -108:
        result = "invalid meta-code syntax";
        break;
      case -106:
        result = "end pattern at control";
        break;
      case -105:
        result = "end pattern at meta";
        break;
      case -104:
        result = "end pattern at escape";
        break;
      case -103:
        result = "premature end of char-class";
        break;
      case -102:
        result = "empty char-class";
        break;
      case -101:
        result = "end pattern at left bracket";
        break;
      case -100:
        result = "end pattern at left brace";
        break;
      default:
        v2 = a1 + 30;
        result = "mismatch";
        switch ( v2 )
        {
          case 0:
            result = "invalid argument";
            break;
          case 1:
          case 2:
          case 3:
          case 4:
          case 5:
          case 6:
          case 10:
          case 20:
          case 21:
          case 22:
          case 23:
          case 26:
            return "undefined error code";
          case 7:
            result = "fail to initialize";
            break;
          case 8:
            result = "can't convert to wide-char on specified multibyte-encoding";
            break;
          case 9:
            result = "default multibyte-encoding is not set";
            break;
          case 11:
            result = "subexp-call-limit-in-search over";
            break;
          case 12:
            result = "retry-limit-in-search over";
            break;
          case 13:
            result = "retry-limit-in-match over";
            break;
          case 14:
            result = "parse depth limit over";
            break;
          case 15:
            result = "match-stack limit over";
            break;
          case 16:
            result = "unexpected bytecode (bug)";
            break;
          case 17:
            result = "undefined bytecode (bug)";
            break;
          case 18:
            result = "stack error (bug)";
            break;
          case 19:
            result = "internal parser error (bug)";
            break;
          case 24:
            result = "undefined type (bug)";
            break;
          case 25:
            result = "fail to memory allocation";
            break;
          case 27:
            result = "abort";
            break;
          case 28:
            result = "no support in this configuration";
            break;
          case 29:
            return result;
          default:
            if ( a1 != -400 )
              return "undefined error code";
            result = "invalid code point value";
            break;
        }
        break;
    }
  }
  else if ( a1 <= -404 )
  {
    if ( a1 == -500 )
    {
      return "library is not initialized";
    }
    else if ( a1 == -406 )
    {
      return "very inefficient pattern";
    }
    else
    {
      return "undefined error code";
    }
  }
  else if ( a1 == -403 )
  {
    return "invalid combination of options";
  }
  else if ( a1 == -402 )
  {
    return "not supported encoding combination";
  }
  else
  {
    return "too big wide-char value";
  }
  return result;
}

// +[NSHTTPURLResponse httpMessageDescriptionForResponseCode:] @ 0x10001e67c
id __cdecl +[NSHTTPURLResponse httpMessageDescriptionForResponseCode:](id a1, SEL a2, signed __int64 a3)
{
  id result; // x0
  unsigned __int64 v4; // x8

  if ( a3 <= 399 )
  {
    if ( a3 > 205 )
    {
      if ( a3 > 302 )
      {
        if ( a3 <= 304 )
        {
          if ( a3 == 303 )
            return CFSTR("See Other");
          else
            return CFSTR("Not Modified");
        }
        if ( a3 == 305 )
          return CFSTR("Use Proxy");
        if ( a3 == 307 )
          return CFSTR("Temporary Redirect");
      }
      else
      {
        if ( a3 > 300 )
        {
          if ( a3 == 301 )
            return CFSTR("Moved Permanently");
          else
            return CFSTR("Found");
        }
        if ( a3 == 206 )
          return CFSTR("Partial Content");
        if ( a3 == 300 )
          return CFSTR("Multiple Choices");
      }
    }
    else
    {
      if ( a3 > 201 )
      {
        if ( a3 > 203 )
        {
          if ( a3 == 204 )
            return CFSTR("No Content");
          else
            return CFSTR("Reset Content");
        }
        else if ( a3 == 202 )
        {
          return CFSTR("Accepted");
        }
        else
        {
          return CFSTR("Non-Authoritative Information");
        }
      }
      if ( a3 > 199 )
      {
        if ( a3 == 200 )
          return CFSTR("OK");
        else
          return CFSTR("Created");
      }
      if ( a3 == 100 )
        return CFSTR("Continue");
      if ( a3 == 101 )
        return CFSTR("Switching Protocols");
    }
    goto LABEL_67;
  }
  if ( a3 > 499 )
  {
    if ( a3 <= 502 )
    {
      if ( a3 != 500 )
      {
        if ( a3 == 501 )
          return CFSTR("Not Implemented");
        else
          return CFSTR("Bad Gateway");
      }
      return CFSTR("Internal Server Error");
    }
    switch ( a3 )
    {
      case 503LL:
        return CFSTR("Service Unavailable");
      case 504LL:
        return CFSTR("Gateway Time-out");
      case 505LL:
        return CFSTR("HTTP Version not supported");
    }
LABEL_67:
    v4 = a3 / 100 - 1;
    if ( v4 <= 3 )
      return off_100718E50[v4];
    return CFSTR("Internal Server Error");
  }
  switch ( a3 )
  {
    case 400LL:
      result = CFSTR("Bad Request");
      break;
    case 401LL:
      result = CFSTR("Unauthorized");
      break;
    case 402LL:
      result = CFSTR("Payment Required");
      break;
    case 403LL:
      result = CFSTR("Forbidden");
      break;
    case 404LL:
      result = CFSTR("Not Found");
      break;
    case 405LL:
      result = CFSTR("Method Not Allowed");
      break;
    case 406LL:
      result = CFSTR("Not Acceptable");
      break;
    case 407LL:
      result = CFSTR("Proxy Authentication Required");
      break;
    case 408LL:
      result = CFSTR("Request Time-out");
      break;
    case 409LL:
      result = CFSTR("Conflict");
      break;
    case 410LL:
      result = CFSTR("Gone");
      break;
    case 411LL:
      result = CFSTR("Length Required");
      break;
    case 412LL:
      result = CFSTR("Precondition Failed");
      break;
    case 413LL:
      result = CFSTR("Request Entity Too Large");
      break;
    case 414LL:
      result = CFSTR("Request-URI Too Large");
      break;
    case 415LL:
      result = CFSTR("Unsupported Media Type");
      break;
    case 416LL:
      result = CFSTR("Requested range not satisfiable");
      break;
    case 417LL:
      result = CFSTR("Expectation Failed");
      break;
    default:
      goto LABEL_67;
  }
  return result;
}

// _nghttp2_strerror @ 0x100457230
const char *__fastcall nghttp2_strerror(int a1)
{
  const char *result; // x0

  if ( a1 <= -902 )
  {
    if ( a1 > -904 )
    {
      if ( a1 == -903 )
        return "Received bad client magic byte string";
      else
        return "The user callback function failed";
    }
    else if ( a1 == -905 )
    {
      return "Too many CONTINUATION frames following a HEADER frame";
    }
    else if ( a1 == -904 )
    {
      return "Flooding was detected in this HTTP/2 session, and it must be closed";
    }
    else
    {
      return "Unknown error code";
    }
  }
  else
  {
    switch ( a1 )
    {
      case -537:
        return "SETTINGS frame contained more than the maximum allowed entries";
      case -536:
        return "When a local endpoint expects to receive SETTINGS frame, it receives an other type of frame";
      case -535:
        return "Cancel";
      case -534:
        return "Internal error";
      case -533:
        return "Stream was refused";
      case -532:
        return "Violation in HTTP messaging rule";
      case -531:
        return "Invalid HTTP header field was received";
      case -530:
        return "The current session is closing";
      case -529:
        return "DATA or HEADERS frame has already been submitted for the stream";
      case -528:
        return "Server push is disabled by peer";
      case -527:
        return "Too many inflight SETTINGS";
      case -526:
        return "Callback was paused by the application";
      case -525:
        return "Insufficient buffer size given to function";
      case -524:
        return "Flow control error";
      case -523:
        return "Header compression/decompression error";
      case -522:
        return "The length of the frame is invalid";
      case -521:
        return "The user callback function failed due to the temporal error";
      case -520:
        return "Unknown error code";
      case -519:
        return "Invalid state";
      case -518:
        return "Invalid header block";
      case -517:
        return "GOAWAY has already been sent";
      case -516:
        return "request HEADERS is not allowed";
      case -515:
        return "Another DATA frame has already been deferred";
      case -514:
        return "Invalid stream state";
      case -513:
        return "Stream ID is invalid";
      case -512:
        return "The transmission is not allowed for this stream";
      case -511:
        return "Stream is closing";
      case -510:
        return "Stream was already closed or invalid";
      case -509:
        return "No more Stream ID available";
      case -508:
        return "Data transfer deferred";
      case -507:
        return "EOF";
      case -506:
        return "Invalid frame octets";
      case -505:
        return "Protocol error";
      case -504:
        return "Operation would block";
      case -503:
        return "Unsupported SPDY version";
      case -502:
        return "Out of buffer space";
      case -501:
        return "Invalid argument";
      default:
        if ( a1 == -901 )
        {
          result = "Out of memory";
        }
        else
        {
          if ( a1 )
            return "Unknown error code";
          result = "Success";
        }
        break;
    }
  }
  return result;
}

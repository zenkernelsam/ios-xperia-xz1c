// _nghttp3_strerror @ 0x1004641b4
const char *__fastcall nghttp3_strerror(int a1)
{
  if ( a1 <= -403 )
  {
    if ( a1 <= -607 )
    {
      if ( a1 <= -610 )
      {
        switch ( a1 )
        {
          case -902:
            return "ERR_CALLBACK_FAILURE";
          case -901:
            return "ERR_NOMEM";
          case -610:
            return "ERR_H3_EXCESSIVE_LOAD";
        }
        return "(unknown)";
      }
      if ( a1 == -609 )
      {
        return "ERR_H3_STREAM_CREATION_ERROR";
      }
      else if ( a1 == -608 )
      {
        return "ERR_H3_SETTINGS_ERROR";
      }
      else
      {
        return "ERR_H3_ID_ERROR";
      }
    }
    else if ( a1 <= -604 )
    {
      if ( a1 == -606 )
      {
        return "ERR_H3_GENERAL_PROTOCOL_ERROR";
      }
      else if ( a1 == -605 )
      {
        return "ERR_CLOSED_CRITICAL_STREAM";
      }
      else
      {
        return "ERR_H3_INTERNAL_ERROR";
      }
    }
    else
    {
      if ( a1 > -602 )
      {
        if ( a1 == -601 )
          return "ERR_H3_FRAME_UNEXPECTED";
        if ( a1 == -403 )
          return "ERR_QPACK_DECODER_STREAM_ERROR";
        return "(unknown)";
      }
      if ( a1 == -603 )
        return "ERR_H3_MISSING_SETTINGS";
      else
        return "ERR_H3_FRAME_ERROR";
    }
  }
  else
  {
    if ( a1 <= -108 )
    {
      if ( a1 > -112 )
      {
        if ( a1 > -110 )
        {
          if ( a1 == -109 )
            return "ERR_QPACK_HEADER_TOO_LARGE";
          else
            return "ERR_QPACK_FATAL";
        }
        else if ( a1 == -111 )
        {
          return "ERR_CONN_CLOSING";
        }
        else
        {
          return "ERR_STREAM_NOT_FOUND";
        }
      }
      switch ( a1 )
      {
        case -402:
          return "ERR_QPACK_ENCODER_STREAM_ERROR";
        case -401:
          return "ERR_QPACK_DECOMPRESSION_FAILED";
        case -112:
          return "ERR_STREAM_DATA_OVERFLOW";
      }
      return "(unknown)";
    }
    if ( a1 <= -105 )
    {
      if ( a1 == -107 )
      {
        return "ERR_MALFORMED_HTTP_MESSAGING";
      }
      else if ( a1 == -106 )
      {
        return "ERR_REMOVE_HTTP_HEADER";
      }
      else
      {
        return "ERR_MALFORMED_HTTP_HEADER";
      }
    }
    else
    {
      if ( a1 > -103 )
      {
        if ( a1 == -101 )
          return "ERR_INVALID_ARGUMENT";
        if ( a1 == -102 )
          return "ERR_INVALID_STATE";
        return "(unknown)";
      }
      if ( a1 == -104 )
        return "ERR_STREAM_IN_USE";
      else
        return "ERR_WOULDBLOCK";
    }
  }
}

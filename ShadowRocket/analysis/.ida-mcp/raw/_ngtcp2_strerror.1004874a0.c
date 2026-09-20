// _ngtcp2_strerror @ 0x1004874a0
const char *__fastcall ngtcp2_strerror(int a1)
{
  const char *result; // x0

  if ( a1 <= -239 )
  {
    if ( a1 == -502 )
    {
      return "ERR_CALLBACK_FAILURE";
    }
    else if ( a1 == -501 )
    {
      return "ERR_NOMEM";
    }
    else
    {
      return "(unknown)";
    }
  }
  else
  {
    switch ( a1 )
    {
      case -238:
        result = "ERR_IDLE_CLOSE";
        break;
      case -237:
        result = "ERR_VERSION_NEGOTIATION_FAILURE";
        break;
      case -236:
        result = "ERR_HANDSHAKE_TIMEOUT";
        break;
      case -235:
        result = "ERR_VERSION_NEGOTIATION";
        break;
      case -234:
        result = "ERR_NO_VIABLE_PATH";
        break;
      case -233:
        result = "ERR_AEAD_LIMIT_REACHED";
        break;
      case -232:
        result = "ERR_DROP_CONN";
        break;
      case -231:
        result = "ERR_RETRY";
        break;
      case -230:
        result = "ERR_WRITE_MORE";
        break;
      case -229:
        result = "ERR_CRYPTO_BUFFER_EXCEEDED";
        break;
      case -228:
        result = "ERR_INTERNAL";
        break;
      case -227:
        result = "ERR_CONN_ID_BLOCKED";
        break;
      case -226:
        result = "ERR_DISCARD_PKT";
        break;
      case -225:
        result = "ERR_TRANSPORT_PARAM";
        break;
      case -224:
        result = "ERR_DRAINING";
        break;
      case -223:
        result = "ERR_CLOSING";
        break;
      case -222:
        result = "ERR_RECV_VERSION_NEGOTIATION";
        break;
      case -221:
        result = "ERR_STREAM_STATE";
        break;
      case -220:
        result = "ERR_STREAM_NOT_FOUND";
        break;
      case -219:
        result = "ERR_STREAM_SHUT_WR";
        break;
      case -218:
        result = "ERR_DECRYPT";
        break;
      case -217:
        result = "ERR_FRAME_ENCODING";
        break;
      case -216:
        result = "ERR_MALFORMED_TRANSPORT_PARAM";
        break;
      case -215:
        result = "ERR_REQUIRED_TRANSPORT_PARAM";
        break;
      case -214:
        result = "ERR_PKT_NUM_EXHAUSTED";
        break;
      case -213:
        result = "ERR_CRYPTO";
        break;
      case -212:
        result = "ERR_FINAL_SIZE";
        break;
      case -211:
        result = "ERR_STREAM_LIMIT";
        break;
      case -210:
        result = "ERR_CONNECTION_ID_LIMIT";
        break;
      case -209:
        result = "ERR_FLOW_CONTROL";
        break;
      case -208:
        result = "ERR_STREAM_DATA_BLOCKED";
        break;
      case -207:
        result = "ERR_STREAM_IN_USE";
        break;
      case -206:
        result = "ERR_STREAM_ID_BLOCKED";
        break;
      case -205:
        result = "ERR_ACK_FRAME";
        break;
      case -204:
        result = "ERR_INVALID_STATE";
        break;
      case -203:
        result = "ERR_PROTO";
        break;
      case -202:
        result = "ERR_NOBUF";
        break;
      case -201:
        result = "ERR_INVALID_ARGUMENT";
        break;
      default:
        if ( a1 )
          return "(unknown)";
        result = "NO_ERROR";
        break;
    }
  }
  return result;
}

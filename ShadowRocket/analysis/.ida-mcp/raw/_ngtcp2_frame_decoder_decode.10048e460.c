// _ngtcp2_frame_decoder_decode @ 0x10048e460
__int64 __fastcall ngtcp2_frame_decoder_decode(__int64 a1, __int64 *a2, _BYTE *a3, unsigned __int64 a4)
{
  __int64 result; // x0
  __int64 v5; // x9

  if ( !a4 )
    return -217;
  switch ( *a3 )
  {
    case 0:
      result = ngtcp2_pkt_decode_padding_frame(a2, a3, a4);
      break;
    case 1:
      *a2 = 1;
      result = 1;
      break;
    case 2:
    case 3:
      a2[9] = a1;
      result = ngtcp2_pkt_decode_ack_frame(a2, a3, a4);
      break;
    case 4:
      result = ngtcp2_pkt_decode_reset_stream_frame(a2, a3, a4);
      break;
    case 5:
      result = ngtcp2_pkt_decode_stop_sending_frame(a2, a3, a4);
      break;
    case 6:
      a2[5] = a1;
      result = ngtcp2_pkt_decode_crypto_frame((__int64)a2, (__int64)a3, a4);
      break;
    case 7:
      result = ngtcp2_pkt_decode_new_token_frame(a2, a3, a4);
      break;
    case 0x10:
      result = ngtcp2_pkt_decode_max_data_frame(a2, a3, a4);
      break;
    case 0x11:
      result = ngtcp2_pkt_decode_max_stream_data_frame(a2, a3, a4);
      break;
    case 0x12:
    case 0x13:
      result = ngtcp2_pkt_decode_max_streams_frame(a2, a3, a4);
      break;
    case 0x14:
      result = ngtcp2_pkt_decode_data_blocked_frame(a2, a3, a4);
      break;
    case 0x15:
      result = ngtcp2_pkt_decode_stream_data_blocked_frame(a2, a3, a4);
      break;
    case 0x16:
    case 0x17:
      result = ngtcp2_pkt_decode_streams_blocked_frame(a2, a3, a4);
      break;
    case 0x18:
      result = ngtcp2_pkt_decode_new_connection_id_frame(a2, a3, a4);
      break;
    case 0x19:
      result = ngtcp2_pkt_decode_retire_connection_id_frame(a2, a3, a4);
      break;
    case 0x1A:
      if ( a4 < 9 )
        return -217;
      v5 = 26;
      goto LABEL_17;
    case 0x1B:
      if ( a4 < 9 )
        return -217;
      v5 = 27;
LABEL_17:
      *a2 = v5;
      ngtcp2_cpymem(a2 + 1, a3 + 1, 8);
      result = 9;
      break;
    case 0x1C:
    case 0x1D:
      result = ngtcp2_pkt_decode_connection_close_frame(a2, a3, a4);
      break;
    case 0x1E:
      *a2 = 30;
      result = 1;
      break;
    case 0x30:
    case 0x31:
      a2[3] = a1;
      result = ngtcp2_pkt_decode_datagram_frame(a2, a3, a4);
      break;
    default:
      if ( (*a3 & 0xF8) != 8 )
        return -217;
      a2[5] = a1;
      result = ngtcp2_pkt_decode_stream_frame(a2, a3, a4);
      break;
  }
  return result;
}

// _ngtcp2_pkt_encode_frame @ 0x10048f4a0
__int64 __fastcall ngtcp2_pkt_encode_frame(_BYTE *a1, unsigned __int64 a2, _QWORD *a3)
{
  __int64 v3; // x8

  v3 = -201;
  switch ( *a3 )
  {
    case 0LL:
      if ( a3[1] > a2 )
        return -202;
      bzero(a1, a3[1]);
      return a3[1];
    case 1LL:
      if ( !a2 )
        return -202;
      v3 = 1;
      *a1 = 1;
      return v3;
    case 2LL:
    case 3LL:
      return ngtcp2_pkt_encode_ack_frame(a1, a2, a3);
    case 4LL:
      return ngtcp2_pkt_encode_reset_stream_frame(a1, a2, a3);
    case 5LL:
      return ngtcp2_pkt_encode_stop_sending_frame(a1, a2, a3);
    case 6LL:
      return ngtcp2_pkt_encode_crypto_frame(a1, a2, a3);
    case 7LL:
      return ngtcp2_pkt_encode_new_token_frame(a1, a2, a3);
    case 8LL:
      return ngtcp2_pkt_encode_stream_frame(a1, a2, a3);
    case 0x10LL:
      return ngtcp2_pkt_encode_max_data_frame(a1, a2, a3);
    case 0x11LL:
      return ngtcp2_pkt_encode_max_stream_data_frame(a1, a2, a3);
    case 0x12LL:
    case 0x13LL:
      return ngtcp2_pkt_encode_max_streams_frame(a1, a2, a3);
    case 0x14LL:
      return ngtcp2_pkt_encode_data_blocked_frame(a1, a2, a3);
    case 0x15LL:
      return ngtcp2_pkt_encode_stream_data_blocked_frame(a1, a2, a3);
    case 0x16LL:
    case 0x17LL:
      return ngtcp2_pkt_encode_streams_blocked_frame(a1, a2, a3);
    case 0x18LL:
      return ngtcp2_pkt_encode_new_connection_id_frame(a1, a2, a3);
    case 0x19LL:
      return ngtcp2_pkt_encode_retire_connection_id_frame(a1, a2, a3);
    case 0x1ALL:
      return ngtcp2_pkt_encode_path_challenge_frame(a1, a2, a3);
    case 0x1BLL:
      return ngtcp2_pkt_encode_path_response_frame(a1, a2, a3);
    case 0x1CLL:
    case 0x1DLL:
      return ngtcp2_pkt_encode_connection_close_frame(a1, a2, a3);
    case 0x1ELL:
      if ( !a2 )
        return -202;
      *a1 = 30;
      return 1;
    case 0x30LL:
    case 0x31LL:
      return ngtcp2_pkt_encode_datagram_frame(a1, a2, a3);
    default:
      return v3;
  }
}

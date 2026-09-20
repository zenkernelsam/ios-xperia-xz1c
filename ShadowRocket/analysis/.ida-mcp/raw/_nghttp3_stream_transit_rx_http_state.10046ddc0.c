// _nghttp3_stream_transit_rx_http_state @ 0x10046ddc0
__int64 __fastcall nghttp3_stream_transit_rx_http_state(__int64 a1, int a2)
{
  int v2; // w8
  __int64 result; // x0
  int v5; // w8
  int v6; // w8
  unsigned int v7; // w9
  __int64 v8; // x0

  v2 = *(_DWORD *)(a1 + 600);
  result = 4294966695LL;
  switch ( v2 )
  {
    case 0:
      nghttp3_unreachable_fail("nghttp3_stream.c", 1063, "nghttp3_stream_transit_rx_http_state");
      goto LABEL_60;
    case 1:
      if ( a2 != 2 )
        return result;
      v5 = 2;
      goto LABEL_51;
    case 2:
      goto LABEL_16;
    case 3:
      switch ( a2 )
      {
        case 0:
          goto LABEL_48;
        case 4:
          goto LABEL_33;
        case 2:
          goto LABEL_31;
      }
      result = nghttp3_unreachable_fail("nghttp3_stream.c", 1096, "nghttp3_stream_transit_rx_http_state");
LABEL_16:
      if ( a2 != 3 )
        sub_1005276F0(result);
      v5 = 3;
      goto LABEL_51;
    case 4:
      if ( a2 != 1 )
        sub_1005276C8(4294966695LL);
      v5 = 5;
      goto LABEL_51;
    case 5:
      if ( !a2 )
      {
LABEL_48:
        v5 = 4;
        goto LABEL_51;
      }
      if ( a2 != 4 )
      {
        if ( a2 != 2 )
          goto LABEL_62;
LABEL_31:
        if ( (*(_BYTE *)(a1 + 636) & 0x80) == 0 )
        {
          v5 = 6;
          goto LABEL_51;
        }
        return result;
      }
LABEL_33:
      result = nghttp3_http_on_remote_end_stream(a1);
      if ( (_DWORD)result )
        return result;
      v5 = 8;
      goto LABEL_51;
    case 6:
      if ( a2 != 3 )
        sub_1005276A0(4294966695LL);
      v5 = 7;
      goto LABEL_51;
    case 7:
      if ( a2 != 4 )
        return result;
      goto LABEL_33;
    case 8:
    case 16:
      return result;
    case 9:
      if ( a2 == 2 )
        goto LABEL_36;
      return result;
    case 10:
      if ( a2 != 3 )
        sub_100527678(4294966695LL);
      v5 = 11;
      goto LABEL_51;
    case 11:
      if ( a2 )
      {
        if ( a2 == 4 )
        {
LABEL_44:
          result = nghttp3_http_on_remote_end_stream(a1);
          if ( (_DWORD)result )
            return result;
          v5 = 16;
        }
        else
        {
          if ( a2 != 2 )
            goto LABEL_63;
          v6 = *(_DWORD *)(a1 + 632);
          if ( v6 == -1 )
          {
LABEL_36:
            v5 = 10;
            goto LABEL_51;
          }
          v7 = v6 - 200;
          v5 = 14;
          if ( v7 <= 0x63 && (*(_DWORD *)(a1 + 636) & 0x80) != 0 )
            return result;
        }
      }
      else
      {
        if ( (*(_BYTE *)(a1 + 637) & 0x20) != 0 )
          return result;
LABEL_50:
        v5 = 12;
      }
      goto LABEL_51;
    case 12:
      if ( a2 != 1 )
        sub_100527650(4294966695LL);
      v5 = 13;
      goto LABEL_51;
    case 13:
      switch ( a2 )
      {
        case 0:
          goto LABEL_50;
        case 4:
          goto LABEL_44;
        case 2:
          if ( (*(_BYTE *)(a1 + 636) & 0x80) == 0 || (unsigned int)(*(_DWORD *)(a1 + 632) - 200) >= 0x64 )
          {
            v5 = 14;
LABEL_51:
            result = 0;
            *(_DWORD *)(a1 + 600) = v5;
          }
          break;
        default:
LABEL_61:
          nghttp3_unreachable_fail("nghttp3_stream.c", 1205, "nghttp3_stream_transit_rx_http_state");
LABEL_62:
          nghttp3_unreachable_fail("nghttp3_stream.c", 1122, "nghttp3_stream_transit_rx_http_state");
LABEL_63:
          v8 = nghttp3_unreachable_fail("nghttp3_stream.c", 1179, "nghttp3_stream_transit_rx_http_state");
          return nghttp3_stream_empty_headers_allowed(v8);
      }
      return result;
    case 14:
      if ( a2 != 3 )
        sub_100527628(4294966695LL);
      v5 = 15;
      goto LABEL_51;
    case 15:
      if ( a2 != 4 )
        return result;
      goto LABEL_44;
    default:
LABEL_60:
      nghttp3_unreachable_fail("nghttp3_stream.c", 1224, "nghttp3_stream_transit_rx_http_state");
      goto LABEL_61;
  }
}

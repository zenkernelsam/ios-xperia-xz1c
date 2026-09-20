// _ngtcp2_fmt_write_stateless_reset_token @ 0x1004877e8
__int64 __fastcall ngtcp2_fmt_write_stateless_reset_token(__int64 a1, __int64 a2)
{
  return ngtcp2_encode_hex(a1, a2, 16);
}

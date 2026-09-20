// _ngtcp2_fmt_write_cid @ 0x1004877e0
__int64 __fastcall ngtcp2_fmt_write_cid(__int64 a1, _QWORD *a2)
{
  return ngtcp2_encode_hex(a1, a2 + 1, *a2);
}

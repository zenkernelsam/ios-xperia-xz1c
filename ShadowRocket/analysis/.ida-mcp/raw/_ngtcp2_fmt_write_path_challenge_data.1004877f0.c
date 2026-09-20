// _ngtcp2_fmt_write_path_challenge_data @ 0x1004877f0
__int64 __fastcall ngtcp2_fmt_write_path_challenge_data(__int64 a1, __int64 a2)
{
  return ngtcp2_encode_hex(a1, a2, 8);
}

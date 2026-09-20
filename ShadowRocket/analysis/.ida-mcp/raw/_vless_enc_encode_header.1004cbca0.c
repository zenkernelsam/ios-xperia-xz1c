// _vless_enc_encode_header @ 0x1004cbca0
__int64 __fastcall vless_enc_encode_header(__int64 result, __int16 a2)
{
  *(_WORD *)result = 791;
  *(_BYTE *)(result + 2) = 3;
  *(_BYTE *)(result + 3) = HIBYTE(a2);
  *(_BYTE *)(result + 4) = a2;
  return result;
}

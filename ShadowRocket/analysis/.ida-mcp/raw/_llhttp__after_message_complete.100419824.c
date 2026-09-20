// _llhttp__after_message_complete @ 0x100419824
__int64 __fastcall llhttp__after_message_complete(__int64 a1)
{
  __int64 result; // x0

  result = llhttp_should_keep_alive();
  *(_BYTE *)(a1 + 81) = 0;
  *(_WORD *)(a1 + 82) = 0;
  return result;
}

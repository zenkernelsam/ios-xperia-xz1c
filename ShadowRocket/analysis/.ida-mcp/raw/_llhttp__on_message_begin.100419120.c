// _llhttp__on_message_begin @ 0x100419120
__int64 __fastcall llhttp__on_message_begin(__int64 a1)
{
  __int64 (**v1)(void); // x8

  v1 = *(__int64 (***)(void))(a1 + 88);
  if ( v1 && *v1 )
    return (*v1)();
  else
    return 0;
}

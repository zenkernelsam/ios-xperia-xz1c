// _llhttp__on_chunk_extension_value_complete @ 0x100419608
__int64 __fastcall llhttp__on_chunk_extension_value_complete(__int64 a1)
{
  __int64 v1; // x8
  __int64 (*v2)(void); // x1

  v1 = *(_QWORD *)(a1 + 88);
  if ( v1 && (v2 = *(__int64 (**)(void))(v1 + 168)) != 0 )
    return v2();
  else
    return 0;
}

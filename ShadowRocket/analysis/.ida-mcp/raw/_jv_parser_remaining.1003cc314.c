// _jv_parser_remaining @ 0x1003cc314
__int64 __fastcall jv_parser_remaining(__int64 a1)
{
  if ( *(_QWORD *)a1 )
    return (unsigned int)(*(_DWORD *)(a1 + 8) - *(_DWORD *)(a1 + 12));
  else
    return 0;
}

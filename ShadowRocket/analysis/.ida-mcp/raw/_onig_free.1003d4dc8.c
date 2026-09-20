// _onig_free @ 0x1003d4dc8
void __fastcall onig_free(void **a1)
{
  if ( a1 )
  {
    onig_free_body(a1);
    free(a1);
  }
}

// _tunnel_free @ 0x1003ab9a0 size=0x30
void __fastcall tunnel_free(void *a1)
{
  if ( a1 )
  {
    bzero(a1, 0x4B8u);
    free(a1);
  }
}
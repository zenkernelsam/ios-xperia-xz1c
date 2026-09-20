// -[DLWHTTPRewriteRule addAction:] @ 0x1001d7948
void __cdecl -[DLWHTTPRewriteRule addAction:](DLWHTTPRewriteRule *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x0
  void *v6; // x0
  __int64 v7; // x8
  unsigned __int64 v8; // x8
  char *v9; // x0

  v4 = objc_retain(a3);
  v5 = objc_msgSend(v4, "actionType");
  if ( v5 == (void *)1 )
  {
    v8 = (unsigned __int64)objc_msgSend(v4, "type") - 1;
    if ( v8 > 3 )
      goto LABEL_10;
    v7 = qword_10055FFD0[v8];
  }
  else if ( v5 || (v6 = objc_msgSend(v4, "type"), v6 == (void *)1) )
  {
    v7 = 8;
  }
  else
  {
    if ( v6 != (void *)2 )
      goto LABEL_10;
    v7 = 16;
  }
  ++*(Class *)((char *)&self->super.isa + v7);
LABEL_10:
  v9 = (char *)objc_msgSend(v4, "type");
  if ( (unsigned __int64)(v9 - 1) <= 3 )
    objc_msgSend(*(id *)((char *)&self->super.isa + qword_10055FFF0[(_QWORD)(v9 - 1)]), "addObject:", v4);
  objc_release(v4);
}

// -[DLWXHTTPSession total] @ 0x10005cbe0 size=0x84
unsigned __int64 __cdecl -[DLWXHTTPSession total](DLWXHTTPSession *self, SEL a2)
{
  DLWXHTTPConfig *v3; // x19
  GCDLinkedMap *v4; // x0
  GCDLinkedMap *v5; // x20
  unsigned __int64 v6; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
  if ( (unsigned int)-[DLWXHTTPConfig httpVersion](v3, "httpVersion") > 1 )
    v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession lmap](self, "lmap"));
  else
    v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession map](self, "map"));
  v5 = v4;
  v6 = -[GCDLinkedMap count](v4, "count");
  objc_release(v5);
  objc_release(v3);
  return v6;
}
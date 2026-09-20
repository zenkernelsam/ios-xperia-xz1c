// +[DLWHTTP2Header isForbiddenHeader:] @ 0x1000ebacc
bool __cdecl +[DLWHTTP2Header isForbiddenHeader:](id a1, SEL a2, id a3)
{
  __int64 v3; // x20
  id v4; // x19
  void *v5; // x20
  void *v6; // x21
  unsigned __int8 v7; // w19

  v3 = qword_100801650;
  v4 = objc_retain(a3);
  if ( v3 != -1 )
    sub_1005214B4();
  v5 = (void *)qword_100801648;
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "lowercaseString"));
  objc_release(v4);
  v7 = (unsigned __int8)objc_msgSend(v5, "containsObject:", v6);
  objc_release(v6);
  return v7;
}

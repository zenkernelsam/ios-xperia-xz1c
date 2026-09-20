// -[DLWServer closeUDPSession:] @ 0x100023a48 size=0xb4
void __cdecl -[DLWServer closeUDPSession:](DLWServer *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x0
  void *v6; // x20
  void *v7; // x21
  NSNumber *v8; // x22

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_getAssociatedObject(self, &unk_1008013D0));
  v6 = v5;
  if ( v5 )
  {
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "smap"));
    v8 = objc_retainAutoreleasedReturnValue(
           +[NSNumber numberWithUnsignedLongLong:](
             &OBJC_CLASS___NSNumber,
             "numberWithUnsignedLongLong:",
             objc_msgSend(v4, "sessionId")));
    objc_msgSend(v7, "removeObjectForKey:", v8);
    objc_release(v8);
    objc_release(v7);
  }
  objc_release(v6);
  objc_release(v4);
}
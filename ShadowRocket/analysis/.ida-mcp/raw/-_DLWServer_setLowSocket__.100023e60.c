// -[DLWServer setLowSocket:] @ 0x100023e60
void __cdecl -[DLWServer setLowSocket:](DLWServer *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x0
  void *v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_getAssociatedObject(self, &unk_1008013D0));
  v6 = v5;
  if ( v5 )
    objc_msgSend(v5, "stop");
  objc_setAssociatedObject(self, &unk_1008013D0, v4, (void *)1);
  objc_release(v6);
  objc_release(v4);
}

// -[DLWServer supportsECH] @ 0x10006846c
bool __cdecl -[DLWServer supportsECH](DLWServer *self, SEL a2)
{
  id v2; // x19
  bool v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWServer serverECH](self, "serverECH"));
  v3 = objc_msgSend(v2, "mode") == (void *)1;
  objc_release(v2);
  return v3;
}

// -[DLWServer select] @ 0x1000638a4
void __cdecl -[DLWServer select](DLWServer *self, SEL a2)
{
  id v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
  objc_msgSend(v3, "selectServer:", self);
  objc_release(v3);
}

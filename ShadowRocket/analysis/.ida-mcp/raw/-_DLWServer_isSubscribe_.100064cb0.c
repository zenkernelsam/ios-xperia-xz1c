// -[DLWServer isSubscribe] @ 0x100064cb0
bool __cdecl -[DLWServer isSubscribe](DLWServer *self, SEL a2)
{
  NSString *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v3 = -[NSString isEqualToString:](v2, "isEqualToString:", CFSTR("Subscribe"));
  objc_release(v2);
  return v3;
}

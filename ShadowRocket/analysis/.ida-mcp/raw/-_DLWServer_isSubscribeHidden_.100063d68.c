// -[DLWServer isSubscribeHidden] @ 0x100063d68
bool __cdecl -[DLWServer isSubscribeHidden](DLWServer *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x21
  unsigned __int8 v5; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("Subscribe")) )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWServer alterId](self, "alterId"));
    v5 = -[NSString hasPrefix:](v4, "hasPrefix:", CFSTR("0"));
    objc_release(v4);
  }
  else
  {
    v5 = 0;
  }
  objc_release(v3);
  return v5;
}

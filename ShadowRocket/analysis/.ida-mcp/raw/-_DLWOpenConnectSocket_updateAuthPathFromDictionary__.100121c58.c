// -[DLWOpenConnectSocket updateAuthPathFromDictionary:] @ 0x100121c58
void __cdecl -[DLWOpenConnectSocket updateAuthPathFromDictionary:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  __int64 v6; // x0

  v4 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket authFormFromDictionary:](self, "authFormFromDictionary:", a3));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("action")));
  v6 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v5, v6) & 1) != 0
    && objc_msgSend(v5, "length")
    && (unsigned int)objc_msgSend(v5, "hasPrefix:", CFSTR("/")) )
  {
    -[DLWOpenConnectSocket setAuthPath:](self, "setAuthPath:", v5);
  }
  objc_release(v5);
  objc_release(v4);
}

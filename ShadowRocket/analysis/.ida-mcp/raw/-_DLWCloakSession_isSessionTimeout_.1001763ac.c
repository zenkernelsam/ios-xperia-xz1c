// -[DLWCloakSession isSessionTimeout] @ 0x1001763ac size=0x78
bool __cdecl -[DLWCloakSession isSessionTimeout](DLWCloakSession *self, SEL a2)
{
  double v3; // d0
  double Current; // d8
  double v5; // d0
  double v6; // d8
  DLWCloakObfs *v7; // x20
  double v8; // d0
  bool v9; // w19

  -[DLWCloakSession lastActive](self, "lastActive");
  if ( v3 == 0.0 )
    return 0;
  Current = CFAbsoluteTimeGetCurrent();
  -[DLWCloakSession lastActive](self, "lastActive");
  v6 = Current - v5;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
  -[DLWCloakObfs streamTimeout](v7, "streamTimeout");
  v9 = v6 >= v8;
  objc_release(v7);
  return v9;
}
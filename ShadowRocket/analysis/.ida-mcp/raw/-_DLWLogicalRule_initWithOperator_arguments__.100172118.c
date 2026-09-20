// -[DLWLogicalRule initWithOperator:arguments:] @ 0x100172118
DLWLogicalRule *__cdecl -[DLWLogicalRule initWithOperator:arguments:](DLWLogicalRule *self, SEL a2, id a3, id a4)
{
  id v6; // x22
  id v7; // x19
  DLWLogicalRule *v8; // x20
  void *v9; // x21
  __int64 v10; // x0
  void *v11; // x21
  _BYTE *v12; // x22
  __int64 v13; // x2
  int v15; // w8
  int v21; // w8
  int v22; // w8
  int v23; // w8
  unsigned int v26; // w8
  int v39; // w0
  objc_super v41; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v41.receiver = self;
  v41.super_class = (Class)&OBJC_CLASS___DLWLogicalRule;
  v8 = -[DLWLogicalRule init](&v41, "init");
  if ( v8 )
  {
    if ( objc_msgSend(v7, "count") == (void *)1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "firstObject"));
      v10 = objc_opt_class(&OBJC_CLASS___NSString);
      -[DLWLogicalRule setIsFinal:](v8, "setIsFinal:", objc_opt_isKindOfClass(v9, v10) & 1);
      objc_release(v9);
    }
    else
    {
      -[DLWLogicalRule setIsFinal:](v8, "setIsFinal:", 0);
    }
    -[DLWLogicalRule setArguments:](v8, "setArguments:", v7);
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uppercaseString"));
    objc_release(v6);
    v12 = objc_msgSend(objc_retainAutorelease(v11), "UTF8String");
    switch ( (unsigned __int64)objc_msgSend(v11, "length") )
    {
      case 2uLL:
        if ( v12[1] != 82 || *v12 != 79 )
          goto LABEL_152;
        v13 = 21;
        break;
      case 3uLL:
        v22 = (unsigned __int8)v12[2];
        if ( v22 == 84 )
        {
          if ( *(_WORD *)v12 != 20302 )
            goto LABEL_152;
          v13 = 22;
        }
        else
        {
          if ( v22 != 68 || *(_WORD *)v12 != 20033 )
            goto LABEL_152;
          v13 = 20;
        }
        break;
      case 4uLL:
        if ( v12[3] != 84 )
          goto LABEL_152;
        if ( *(_WORD *)v12 != 20296 || v12[2] != 83 )
          goto LABEL_152;
        v13 = 3;
        break;
      case 5uLL:
        if ( v12[4] != 80 || *(_DWORD *)v12 != 1229931847 )
          goto LABEL_152;
        v13 = 12;
        break;
      case 6uLL:
        v15 = (unsigned __int8)v12[5];
        if ( v15 == 80 )
        {
          if ( *(_DWORD *)v12 == 760501060 && v12[4] == 73 )
          {
            v13 = 10;
          }
          else
          {
            if ( *(_DWORD *)v12 != 759386707 || v12[4] != 73 )
              goto LABEL_152;
            v13 = 8;
          }
        }
        else
        {
          if ( v15 != 78 )
            goto LABEL_152;
          if ( *(_DWORD *)v12 == 1095585604 && v12[4] == 73 )
          {
            v13 = 0;
          }
          else
          {
            if ( *(_DWORD *)v12 != 1093488713 || v12[4] != 83 )
              goto LABEL_152;
            v13 = 13;
          }
        }
        break;
      case 7uLL:
        v23 = (unsigned __int8)v12[6];
        switch ( v23 )
        {
          case 'R':
            if ( *(_DWORD *)v12 != 1127043145 || *((_WORD *)v12 + 2) != 17481 )
              goto LABEL_152;
            v13 = 14;
            break;
          case 'P':
            if ( *(_DWORD *)v12 != 1414743364 || *((_WORD *)v12 + 2) != 18733 )
              goto LABEL_152;
            v13 = 9;
            break;
          case 'K':
            if ( *(_DWORD *)v12 != 1465140558 || *((_WORD *)v12 + 2) != 21071 )
              goto LABEL_152;
            v13 = 19;
            break;
          default:
            goto LABEL_152;
        }
        break;
      case 8uLL:
        v26 = (unsigned __int8)v12[7];
        if ( v26 > 0x51 )
        {
          if ( v26 == 82 )
          {
            if ( *(_DWORD *)v12 != 758534217 || *(_DWORD *)(v12 + 3) != 1145652013 )
              goto LABEL_152;
            v13 = 16;
          }
          else
          {
            if ( v26 != 84 )
              goto LABEL_152;
            if ( *(_DWORD *)v12 == 760501060 && *(_DWORD *)(v12 + 3) == 1380929581 )
            {
              v13 = 7;
            }
            else
            {
              if ( *(_DWORD *)v12 != 1162630482 || *(_DWORD *)(v12 + 3) != 1163078981 )
                goto LABEL_152;
              v13 = 23;
            }
          }
        }
        else if ( v26 == 54 )
        {
          if ( *(_DWORD *)v12 != 1127043145 || *(_DWORD *)(v12 + 3) != 1380206915 )
            goto LABEL_152;
          v13 = 15;
        }
        else
        {
          if ( v26 != 76 )
            goto LABEL_152;
          if ( *(_DWORD *)v12 != 1414484560 || *(_DWORD *)(v12 + 3) != 1329811284 )
            goto LABEL_152;
          v13 = 11;
        }
        break;
      case 9uLL:
        v21 = (unsigned __int8)v12[8];
        if ( v21 == 88 )
        {
          if ( *(_QWORD *)v12 != 0x454745522D4C5255LL )
            goto LABEL_152;
          v13 = 18;
        }
        else
        {
          if ( v21 != 84 || *(_QWORD *)v12 != 0x524F502D54534544LL )
            goto LABEL_152;
          v13 = 6;
        }
        break;
      case 0xAuLL:
        if ( v12[9] != 84 )
          goto LABEL_152;
        if ( *(_QWORD *)v12 == 0x532D4E49414D4F44LL && v12[8] == 69 )
        {
          v13 = 24;
        }
        else
        {
          if ( *(_QWORD *)v12 != 0x4547412D52455355LL || v12[8] != 78 )
            goto LABEL_152;
          v13 = 17;
        }
        break;
      case 0xBuLL:
        if ( v12[10] != 88 )
          goto LABEL_152;
        if ( *(_QWORD *)v12 != 0x4655532D54534F48LL || *((_WORD *)v12 + 4) != 18758 )
          goto LABEL_152;
        v13 = 5;
        break;
      case 0xCuLL:
        if ( v12[11] != 68 )
          goto LABEL_152;
        if ( *(_QWORD *)v12 != 0x59454B2D54534F48LL || *(_QWORD *)(v12 + 3) != 0x524F5759454B2D54LL )
          goto LABEL_152;
        v13 = 4;
        break;
      case 0xDuLL:
        if ( v12[12] != 88 )
          goto LABEL_152;
        if ( *(_QWORD *)v12 != 0x532D4E49414D4F44LL || *((_DWORD *)v12 + 2) != 1229342293 )
          goto LABEL_152;
        v13 = 2;
        break;
      case 0xEuLL:
        if ( v12[13] != 68 )
          goto LABEL_152;
        if ( *(_QWORD *)v12 != 0x4B2D4E49414D4F44LL || *(_QWORD *)(v12 + 5) != 0x524F5759454B2D4ELL )
          goto LABEL_152;
        v13 = 1;
        break;
      case 0xFuLL:
        if ( v12[14] != 68 )
          goto LABEL_152;
        if ( *(_QWORD *)v12 != 0x572D4E49414D4F44LL || *(_QWORD *)(v12 + 6) != 0x524143444C49572DLL )
          goto LABEL_152;
        v13 = 25;
        break;
      default:
LABEL_152:
        v13 = 26;
        break;
    }
    -[DLWLogicalRule setOperator:](v8, "setOperator:", v13);
    if ( -[DLWLogicalRule isFinal](v8, "isFinal") )
    {
      v39 = -[DLWLogicalRule operator](v8, "operator");
      if ( v39 <= 11 )
      {
        if ( (unsigned int)v39 < 3 )
        {
LABEL_161:
          -[DLWLogicalRule prepareDomainRule](v8, "prepareDomainRule");
          goto LABEL_169;
        }
        if ( (unsigned int)(v39 - 6) < 2 )
          -[DLWLogicalRule prepareDestPort](v8, "prepareDestPort");
      }
      else
      {
        if ( v39 > 13 )
        {
          if ( (unsigned int)(v39 - 14) < 2 )
          {
            -[DLWLogicalRule prepareIpCidr](v8, "prepareIpCidr");
            goto LABEL_169;
          }
          if ( v39 == 18 )
          {
            -[DLWLogicalRule prepareRegex](v8, "prepareRegex");
            goto LABEL_169;
          }
          if ( v39 != 25 )
            goto LABEL_169;
          goto LABEL_161;
        }
        if ( v39 == 12 )
          -[DLWLogicalRule prepareGeoip](v8, "prepareGeoip");
        else
          -[DLWLogicalRule prepareIpAsn](v8, "prepareIpAsn");
      }
    }
  }
  else
  {
    v11 = v6;
  }
LABEL_169:
  objc_release(v7);
  objc_release(v11);
  return v8;
}

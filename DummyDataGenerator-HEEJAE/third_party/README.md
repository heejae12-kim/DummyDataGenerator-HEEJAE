# third_party

## SQLite3 설치 방법

이 프로젝트는 SQLite3 amalgamation을 사용합니다.  
아래 파일 두 개를 이 폴더(`third_party/`)에 직접 받아 넣으세요.

1. https://www.sqlite.org/download.html 접속
2. **"sqlite-amalgamation-XXXXXXXX.zip"** 다운로드
3. 압축 해제 후 아래 두 파일을 이 폴더에 복사:
   - `sqlite3.h`
   - `sqlite3.c`

파일이 있어야 빌드가 됩니다.

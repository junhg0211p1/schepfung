# 실행과 실패

발화 번호는 [원문 검토 기록](source-review.md)을 참조한다.

## 확정

- 예외를 유지하고 실행 중 검사도 허용한다. 예외 가능성을 반환 타입에 `!`로 표현하며 일반 합집합과 구분한다. 처리되지 않은 결점은 전파되고, 결점이 남은 값을 보통 값으로 읽는 연산은 제한된다. §7·§131의 사전 오류 배제 구상보다 구체적인 §11–16·§26의 결정이 우선한다.
- `handle`은 처리한 오류를 이후 결과의 결점 목록에서 제거한다. `throw`와 `return`을 별개의 의미로 나누지 않기로 했다. 핸들러가 `yield`로 대체 값을 제공하는 예가 있다 (§12–15).
- 함수가 반환 타입을 명시했다면 전파될 오류까지 명시해야 한다. 반환 타입이 생략되면 반환 표현식의 결점도 추론에 포함한다. 반환값이 없는 경우의 기본 반환형은 `Null`이며, 무한 실행은 유효한 동작이다 (§9, §15–17).
- `GuardedMutual` 대입의 제약 위반은 `Fault`로 분류한다. 그 실패는 반드시 다뤄야 하며, 일반 결점 결과처럼 버릴 수 없다. [동적 제약](memory.md#동적-제약)

```text
let number = Integer.from(input())
    handle (_: InvalidValueError) {
        yield 0;
    };
print(number);
```

위 조각에서 변환이 해당 오류로 실패하면 대체 값은 0이다. 아래 조각은 변환의 결점이 반환 경로에 남아 있어 명시된 반환 타입과 맞지 않는다.

```text
let process = function(): Integer {
    let number = Integer.from(input());
    return number * 2;
};
```

## 결점이 있는 결과에 대한 사후 처리

`a`가 성공 타입 `A`의 값이고 `B`가 오류 타입이면, `let result: A ! B = a;`로
결점 없이 초기화할 수 있다. `result`의 선언 타입은 `A ! B`이고, 담긴 결과는
결점 없이 원래의 성공값 `a`를 가진다.
[확정 근거](source-review.md#성공값을-결점-가능-타입에-담기)

`T ! Error` 결과를 같은 결점 가능 타입의 변수에 담거나, 복사하거나,
그 타입을 받는 매개변수에 전달할 때는 `handle`이 필요 없다.
성공값을 읽는 연산은 남을 수 있는 결점을 처리한 경로에서만 허용한다.
[결점 결과의 보관과 읽기](source-review.md#함수-밖에서의-결점-보관과-읽기)

결점의 발생 여부를 검사하거나 결점 객체를 얻으려면 `handle`을
사용한다. `result: Integer ! SomeError`에서 `result is SomeError`는
거짓이다. 실제로 `SomeError`가 들어 있어도 `is`는 결점 목록을
검사하지 않는다. `handle (errors: List<SomeError>)`는 그 타입에
맞는 결점이 있을 때만 실행되며, 맞는 결점 전체를 목록으로 받는다.
[결점은 handle로 검사](source-review.md#결점-검사와-검토-묶음-마무리)

```text
let result: Integer ! InvalidValueError = Integer.from(input());

let number = result handle (_: List<InvalidValueError>) {
    printLine("정수를 입력해야 합니다.") handle quit 1;
    quit 1;
};

printLine(number) handle quit 1;
```

`InvalidValueError`가 발생한 경로는 핸들러에서 종료하므로, 다음
문장에 도달하면 `number`의 성공 타입은 `Integer`다. 결점이
여럿이면 핸들러가 선택한 결점만 처리하며, 남은 결점은 다른
핸들러에서 처리하거나 선언된 결점으로 전파한다.

결점 있는 결과를 변수에 저장한 뒤 한 번도 사용하지 않고 버리는 것도 허용한다. 그런 지역 결과를 반환하지 않으면, 그 지역 결과의 결점이 함수 밖으로 전파되지는 않는다. 함수는 반환 타입에서 `!`로 밖에 전달하는 결점을 표현하며, 모듈은 초기화에서 가져오는 쪽으로 전파하는 결점을 `causes`로 선언한다 (명세 검토 대화). [가져오기 결점](modules.md#가져오기-결점)

호출 자체가 유효하면 `send(message);`처럼 결과를 변수에 저장하지 않고 버릴 수도 있다. 반환값을 버리더라도 인수 검사는 적용된다. 예를 들어 `message`는 이미 정의돼 있어야 하며, 결점이 있을 수 있다면 `send`가 성공값과 가능한 결점을 모두 받을 수 있어야 한다 (명세 검토 대화).

```text
// Response와 NotConnectedError가 모두 Stringifiable을 구현한다.
let response: Response ! NotConnectedError = send(message);
print(response);  // 실제 Response 또는 NotConnectedError를 출력
```

```text
let run = function() {
    let response: Response ! NotConnectedError = send(message);
    print(response);
};  // response를 더 사용하지 않고 종료

// 별개의 예: 저장한 결과를 사용하지 않고 종료
let run = function(): Null {
    let response: Response ! NotConnectedError = send(message);
};

// 위 run과 별개의 예: response를 반환하는 run
let run = function(): Response ! NotConnectedError {
    let response: Response ! NotConnectedError = send(message);
    print(response);
    return response;
};
```

결과를 반환하는 마지막 `run`의 반환 타입을 `: Response`로 선언하면 컴파일 오류다. 앞서 결과를 출력했어도 `return response`가 `NotConnectedError`를 반환할 가능성은 남아 있기 때문이다.

컴파일 시점에 확정한 `Error` 객체는 상수로 저장해 실행 중에 사후 처리할 수 있다. 컴파일 중에 발생한 `Fault`는 같은 평가 안에서 처리해야 하며, 처리되지 않은 상태로 상수에 남기면 컴파일 오류다. [컴파일 시점 평가](syntax.md#컴파일-시점-평가)

## 핸들러의 스코프와 종료

핸들러의 처리 범위는 대상 식을 평가하면서 실제로 수행되는 내부 연산까지 포함한다. 예를 들어 `let result = f() + g() handle { ... };`에서 초기화 전체를 감싼 핸들러는 `=`의 검증 오류와 함께 덧셈 `+`와 피연산자 평가에서 발생해 그 핸들러까지 전달되는 결점도 처리할 수 있다. [확정 근거](source-review.md#핸들러의-내부-연산과-scope의-결과-타입)

연산 피연산자나 함수 호출 인수를 평가하다 처리되지 않은 결점이 나오면 그 연산이나 호출의 남은 평가는 진행하지 않고 결점을 바깥의 적용 가능한 `handle`로 전달한다. 덧셈 `f() + g()`에서 `f()`가 결점을 반환하면 `g()`는 평가하지 않는다. 함수 호출 `combine(f(), g())`에서 첫 인수 `f()`가 결점을 반환하면 둘째 인수 `g()`와 `combine`의 본문을 실행하지 않는다. 인수나 피연산자 내부의 핸들러가 결점을 처리하고 값을 내면 바깥 평가를 이어 갈 수 있다. [확정 근거](source-review.md#피연산자와-함수-인수의-결점-전파)

평가가 필요한 피연산자와 호출 인수는 별도로 정한 순서가 없으면 왼쪽부터 평가한다. 단락 평가처럼 피연산자를 건너뛰는 규칙은 그대로 적용한다. 식을 묶는 방향은 [연산자의 결합 규칙](syntax.md#연산자)을 따른다.

### 함수 경계에서의 결점 전파

함수 밖으로 전파할 수 있는 결점은 함수의 반환 타입에 명시적으로 선언해야 한다. 함수 안에서 결점을 처리할 수 있는 바깥 `handle`이 없으면, 명시된 반환 타입이 그 결점을 허용할 때 현재 함수의 실행을 종료하고 결점을 호출 결과로 전달한다. 함수 본문에서 전파 가능한 결점을 발견해도 반환 계약에 암묵적으로 추가하지 않는다. 명시된 반환 타입에 포함되지 않는 결점이 호출자에게 전달될 수 있으면 컴파일 오류다. 진단은 함수가 반환할 수 있는 결점이 반환 타입에 선언되지 않았음을 알린다. [확정 근거](source-review.md#함수-경계에서의-결점-전파)

예를 들어 `parse()`가 `Number ! Error`를 반환하고 `f`에서 그 결점을 처리하지 않는다면, `function(): Number ! Error { return parse(); }`는 결점을 호출자에게 전달할 수 있다. `function(): Number { return parse(); }`는 반환 타입이 그 결점을 허용하지 않으므로 컴파일 오류다.

### 핸들러의 대체 결과

`handle`은 결점을 처리할 스코프를 만든다. `handle (e: Error)`처럼 타입을 지정하면 해당 타입의 결점을 그 스코프에서 처리한다. 결점 매개변수를 생략하면 결점 객체를 바인딩하지 않고 처리 대상 식에서 발생하는 모든 결점을 같은 스코프에서 처리한다 (명세 검토 대화).

```text
operation() handle quit;  // 모든 결점에서 제어 흐름 종료
operation() handle (_: Error) {
    quit;
};  // Error 타입에 해당하는 결점만 처리
```

`handle { f(); }`는 결점이 발생하면 `f()`를 실행하고, 스코프가 끝까지 도달하면 `null`을 결과로 돌려준다. 명시적인 대체 값이 필요하면 `yield`를 사용한다. `quit`에 도달한 경로는 값을 반환하거나 다음 문장으로 진행하지 않는다. 종료 단위가 프로세스 전체인지, 현재 스레드인지는 스레드 모델을 정할 때 다시 검토한다 (명세 검토 대화).

핸들러는 원래 식의 성공 타입에 맞는 대체 값 또는 `null`을 반환할 수 있다. 성공 타입이 `T`이고 핸들러가 `null`로 끝날 수 있으면 전체 식의 성공 타입은 `T | Null`이다. 핸들러가 처리한 오류는 결점 목록에서 제거된다. 식의 결과를 저장하는 경우와 버리는 경우 모두 이 규칙을 적용한다 (명세 검토 대화).

```text
let number = Integer.from(input()) handle {
    print("정수를 입력해야 합니다.");
};  // number의 타입은 Integer | Null

let recovered = Integer.from(input()) handle {
    print("정수를 입력해야 합니다.");
    yield 0;
};  // recovered의 타입은 Integer
```

`handle quit`은 실패한 경로를 종료하므로 성공 타입에 `Null`을 추가하지 않는다.

#### 한 줄 대체식과 축약 연산자

Core 1에서 `value handle fallback`은 결점이 발생했을 때만 대체식을
평가한다. `value handle (_: SomeError) fallback`은 지정한 타입의
결점을 처리한다. 두 형태의 대체식은 각각 `{ yield fallback; }`으로
쓸 수 있다. `yield` 없이 정상 종료하는 핸들러 블록은 `null`을 낸다.

`value !! fallback`은 타입 지정과 결점 바인딩을 생략한
`value handle fallback`의 축약이다. `!! (_: Error)`처럼 결점 타입이나
바인딩을 붙일 수 없다. 예를 들어 `value`가 `Integer32 ! Error`이면
`value !! 42i32`는 성공값을 보존하고, 결점이 발생하면 42를 돌려준다.
[결정 근거](source-review.md#core-1-출력과-제어-흐름-및-연산자)

같은 위치의 타입 지정 없는 `handle`과 `!!`는 결합과 처리 범위가
같다. 두 표기를 섞어 붙이면 기존 [연속 핸들러 규칙](#연속-핸들러)에
따라 왼쪽부터 적용한다. 예를 들어
`a !! recover() handle (_: ReadError) 0`에서 마지막 핸들러는
`recover()`가 새로 반환하는 `ReadError`도 처리할 수 있다.
[두 번째 일괄 승인 근거](source-review.md#core-1-두-번째-일괄-검토-결과)

### 프로세스 명령행 인수

`process::argv()`는 호출 이름을 첫 항목으로 포함하는 읽기 전용
`List<Bytes>`다. 직접 실행에서는 실행 환경이 전달한 `argv[0]`을
그대로 사용한다. 예를 들어 `./a.out`으로 호출하면 첫 항목은 그
호출 이름의 바이트다. 실행기를 통할 때는 실행 대상 파일 경로를
사용자가 넘긴 표기 그대로 첫 항목으로 사용한다. 예를 들어
`schepfung run ./a.schepf --`의 첫 항목은 `./a.schepf`다.

실행기의 옵션은 실행 대상 파일 경로 앞에서 처리한다. 예를 들어
`schepfung run --help`의 `--help`는 실행기 옵션이다. 파일 경로 뒤의
인수는 모두 프로그램에 전달하므로 `schepfung run ./a.schepf --help`의
`--help`는 프로그램의 첫 인수다.
[137–138번 승인](source-review.md#실행기-인수-경계-137138)

`process::args()`는 첫 프로그램 인수부터 읽기 전용
`List<String>`을 제공한다. 실행 파일 이름과 실행기가 소비하는
옵션은 포함하지 않는다. 순서와 빈 인수를 보존하며 인수가 없으면
빈 목록을 반환한다. 여러 번 호출해도 인수는 소비되지 않는다.

문자열 디코딩에 실패하면 `InvalidUTF8Error`에 인수의 위치와 인수
안의 바이트 오프셋을 담아 전달한다. `process::argsBytes()`는
같은 인수를 읽기 전용 `List<Bytes>`로 얻는 경로다. 진입 모듈 본문에서
명시적으로 이 함수들을 호출할 수 있다. `main` 인수 자동 주입은
사용하지 않는다.

옵션 해석은 프로그램이 담당한다. 인수 조회 함수에서
`--`나 `-x`를 옵션으로 해석하지 않는다. 예를 들어
`./a.out -- -x "" --`의 `argv()`는 문자열로 표시하면
`["./a.out", "--", "-x", "", "--"]`이고, `args()`는
`["--", "-x", "", "--"]`다.
[argv와 args 승인](source-review.md#argv와-args의-조회-범위-확정)

프로그램에 이미 전달된 인수의 `--`는 일반 문자열 데이터다.
뒤에 하이픈으로 시작하는 인수나 빈 인수가 와도 그대로 보존한다.
`InvalidUTF8Error.argumentIndex: Natural | Null`은 명령행에서
0 기반 인수 번호를, 줄 입력에서는 `null`을 담는다. 첫
디코딩 실패에는 해당 인수의 바이트 오프셋을 제공하며 부분 목록을
성공값으로 반환하지 않는다. 원시 인수는 디코딩 실패 뒤에도
조회할 수 있다. 프로그램 인수는 실행 중에 읽고, 같은 실행의
모듈 복사본들은 같은 인수 목록을 읽는다.
공개 반환 타입은 각각 `List<String> ! InvalidUTF8Error`와
`List<Bytes>`다. 바이트 조회에서는 UTF-8 디코딩을 시도하지 않는다.
두 API는 실행 환경에서 전달한 인수를 읽는다. 다른 스코프로 목록을
넘겨도 원래 인수 목록은 읽기 전용이다. 실행기가 자체 옵션을 처리하는
경우 자체 구분자만 소비하고 프로그램에 배정한 인수를 순서대로 전달한다.

표준 검증 사례에는 인수 없음, 빈 문자열 한 건, 공백을 포함한 한 건과
공백으로 구분된 두 건, 프로그램에 전달된 `--` 및 실제 따옴표 문자가
포함된다.
[129–136번 승인](source-review.md#core-1-명령행-전달의-후속-승인)
[후속 승인](source-review.md#명령행-인수의-프로그램-경계와-셸-따옴표)
[113–120번 승인](source-review.md#프로세스-인수-계약-확정)

### 종료 상태

`quit 식;`은 `Byte` 값을 종료 상태로 받는다. `quit;`은 종료 상태를 생략한
`quit 0;`과 같다. 숫자 리터럴은 [`LiteralNumber`의 문맥 규칙](types.md#확정)에 따라
기대 타입인 `Byte`로 해석한다. `quit 1;`의 종료 상태는 1이고, `quit 256;`은
`Byte` 범위인 0–255를 벗어나므로 컴파일 오류다. 이미 `Integer32`인 값은 종료
상태로 전달하기 전에 명시적으로 `Byte`로 변환해야 한다.

Core 1.0에서는 [숫자 접미사](types.md#숫자-리터럴의-타입-접미사)를 사용한
`quit 1u8;`도 종료 상태 1을 지정한다. `let status: Byte = 1;`처럼
타입 주석으로 기대 타입을 지정하는 방식과 `quit 1;`의 문맥 해석도 유지한다.
Core 0.25.1에서 내장 `fail()`을 제거했다.
[결정 근거](source-review.md#quit의-기본-종료-상태)

### quit과 스코프 정리

`quit`은 종료 상태 식을 먼저 평가한다. 이 식에 붙은 핸들러는 식의 결점을
처리하고, 식에서 얻은 `Byte`를 종료 상태로 사용한다. 그 뒤 `quit`으로
벗어나는 스코프의 자동 정리를 수행한다. 이 정리에서 발생한
[`ScopeExit` 결점](io.md#자동-닫기-결점)은 `quit`에 붙은 핸들러로
처리할 수 있다.

```text
scope {
    let output = File::openWrite("report.bin") handle quit 1;
    output.writeByte(65) handle quit 1;
    quit 0 handle (_: ScopeExit<CloseError>) {
        quit 1;
    };
};
```

파일 열기와 쓰기가 모두 성공한 경우, 닫기가 성공하면 종료 상태는 0이다.
닫기가 실패하면 `quit`의 핸들러를 실행하고, 이 예제에서는 핸들러 안의
`quit 1;`에 따라 상태 1로 종료한다. 핸들러가 끝까지 실행되면 별도의
스코프 결과값 없이 원래 종료 상태로 종료를 계속한다.

종료 상태 식과 `quit` 양쪽에 핸들러가 있는 예에서
`quit expression() handle H1 handle H2;`는 먼저 `expression() handle H1`을
평가해 종료 상태를 얻고, 정리 결점을 `H2`에서 처리한다는 의미를 보여 준다.
`H1`과 `H2`는 핸들러의 자리표시자다.
[확정 근거](source-review.md#quit의-스코프-정리와-핸들러)

단일 `handle`이 받을 수 있는 결점 타입은 종료 상태 식과 스코프
정리 양쪽의 결점 타입을 합쳐 판정한다. 타입을 지정한 핸들러는
그 타입에 맞는 결점을 처리하고, 타입을 생략하면 양쪽의 모든 결점
타입을 처리 대상으로 삼는다. 결점 타입 목록의 나열 순서는
핸들러의 대상을 바꾸지 않는다. 예를 들어 `exitCode()`가 `Byte ! StatusError`를
반환하고 파일을 닫는 스코프에서 `ScopeExit<CloseError>`가 발생할 수
있다면, 다음 핸들러가 다루는 결과 타입은
`Byte ! StatusError, ScopeExit<CloseError>`다.

```text
quit exitCode() handle {
    // StatusError와 ScopeExit<CloseError>를 처리할 수 있다.
};
```

이 타입은 핸들러가 받을 수 있는 결점의 범위를 나타낸다. 예를 들어
`quit exitCode() handle doSomething();`의 핸들러는 `StatusError`와
`ScopeExit<CloseError>` 양쪽에 적용된다. 종료 상태 식이 성공값 없이
실패하고 핸들러가 원래 종료를 계속하는 경로에는 아래의 `Byte` 대체값
규칙을 적용한다. [기존 근거](source-review.md#타입을-생략한-quit-핸들러) · [후속 사용자 결정](source-review.md#인덱싱종료입력의-후속-결정)

상태 식이 성공값 없이 결점만 반환하고 핸들러가 원래의 `quit`을 계속하는
경로에서는, 핸들러가 대체 종료 상태인 `Byte`를 제공해야 한다.

```text
quit exitCode() handle (_: StatusError) {
    yield 1;
};
```

`exitCode()`가 `StatusError`만 반환하면 `yield 1;`이 상태 1을 제공한다.
이 경로에서 상태를 제공하지 않고 핸들러 끝에 도달하면 컴파일 오류다.
핸들러 안에서 새 `quit`을 실행해 제어를 종료하는 경로에는 원래 `quit`의
상태를 제공할 의무가 없다.
[확정 근거](source-review.md#상태-식에-성공값이-없는-경우)

상태 식이 성공값과 결점을 함께 제공해도 종료 상태를 사용하려면
남은 결점을 처리해야 한다. 핸들러가 새 `Byte`를 산출하면 기존
상태를 그 값으로 대체한다. 예를 들어 `exitCode()`가
`2u8 ! StatusError::new(...)`를 반환하면
`quit exitCode() handle (_: StatusError) { yield 5; };`는 상태 5로
종료한다. 같은 결점을 `keep;`으로 처리하면 상태 2를 사용한다.
이후 정리에서 새로 발생한 결점에는 일반 종료 정리 규칙을 적용한다.

종료 과정은 안쪽 스코프부터 바깥 스코프까지 자동 정리를 모두 시도한다.
한 스코프에서 실패해도 다른 스코프의 정리를 계속한다. 정리를 마친 뒤
실패한 스코프마다 [`ScopeExit`](io.md#자동-닫기-결점) 객체 하나를
보존해 실제 스코프 종료 순서대로 종료 핸들러에 전달한다.
정리 핸들러가 `Byte`를 산출하면 기존 종료 상태를 대체한다.
값을 산출하지 않고 끝나면 기존 상태를 사용한다. 정리 결점 처리나
상태 변경으로 이미 시도한 정리를 자동 재시도하지 않는다.
[177–184번 확정](source-review.md#종료와-입출력-결점-확정)

처리되지 않은 정리 결점이 남아도 실행 환경에 돌려주는 종료 상태는
원래 상태다. 원래 상태가 0이면 그대로 0이다. 컴파일러가 해당 종료
경로에서 정리 결점이 처리되지 않고 남을 수 있다고 판단하면 해당
`quit` 위치에 경고 한 건을 내고, 남을 수 있는 `ScopeExit` 타입을
표시한다. 이 경고에 대응하는 런타임 표준 오류 출력은 요구하지 않는다. [네 번째 일괄 검토 결과](source-review.md#core-1-네-번째-일괄-검토-결과) [세 번째 일괄 승인 근거](source-review.md#core-1-세-번째-일괄-검토-결과)

본문을 생략한 `handle;`은 처리 대상 결점이 발생했을 때
`null`을 대체값으로 제공한다. 결점이 없으면 원래 결과를 유지한다.
`pass` 키워드는 도입하지 않는다.
[후속 승인](source-review.md#빈-핸들러와-복구-경계-확정)

### 값에 결점을 붙이는 중위 연산자

값 식 `value ! error`는 성공값과 결점 객체를 함께 담은 결과를 만든다.
`return 2 ! Error::new("문제");`처럼 반환하거나 대입과 인수 위치에서
쓸 수 있다. 기존의 결점 객체만 반환하는 형태는 성공값 없이 결점을
반환한다. 반환하는 결과는 함수가 선언한 타입 계약을 충족해야 한다.

중위 `!`는 왼쪽을 먼저 평가하고 오른쪽 결점 객체를 붙인다.
피연산자 평가에서 생긴 결점과 새로 붙인 결점은 합쳐 전달한다.
`something ! error1 ! error2`는 `(something ! error1) ! error2`로
묶는다. 왼쪽에 성공값이 없어도 오른쪽을 평가한다. 오른쪽은 `Error`를
충족하는 성공값만 새 결점 객체로 붙인다. 오른쪽의 평가 결점도
보존하며, 오른쪽에 성공값이 없으면 평가 결점만 합친다. 반환 타입은
왼쪽의 성공 타입과 양쪽 평가 및 추가 객체의 가능한 결점 타입을
포함한다. 같은 타입의 결점 객체도 개별적으로 보존하며 타입 목록에는
한 번만 적는다. 평가 중 제어 흐름이 종료되면 이후 합성은 실행하지
않는다.
[후속 승인](source-review.md#중위-결점-합성의-평가와-우선순위-확정)
[승인 근거](source-review.md#중위-결점-합성과-연쇄-확정)

### 여러 결점의 핸들러 처리 범위

타입을 생략한 핸들러는 들어온 모든 결점 객체를 한 번에 처리 대상으로
받는다. 타입을 지정한 핸들러는 지정 타입에 일치하는 객체를 모두 한 번에
받는다. 일치하는 객체가 없으면 기존 결과를 전달하고 본문을 실행하지
않는다. 핸들러가 새 결점을 반환하면 처리되지 않은 결점 뒤에 추가한다.

`ScopeExit<E>`는 바깥 핸들러에 결점 객체 한 건으로 전달된다.
그 안의 개별 정리 실패는 `errors`로 확인한다. 핸들러는 선택된 묶음에 대해 한 번 실행한다.
`handle (errors: List<ReadError>)`는 일치하는 읽기 결점들을 읽기
전용 목록에 연결한다. `List<Error>`는 결점 전체를 받는다. 실행 시
목록은 비어 있지 않으며, 객체가 결과에 들어온 순서를 유지한다.
같은 타입의 객체도 목록에서 각각 접근할 수 있다. 스칼라 표기
`handle (e: ReadError)`는 해당 핸들러가 실행되는 경로에서 매치가
한 건뿐임을 보장할 수 있을 때 허용한다.
[목록 바인딩 승인](source-review.md#결점-목록-바인딩과-일괄-처리-확정)
[후속 승인](source-review.md#여러-결점의-일괄-처리-범위)

타입 지정 목록에는 지정 타입을 충족하는 하위 타입도 들어간다.
`List<ReadError | WriteError>`처럼 합집합을 사용할 수 있으며
여러 구성에 일치하는 객체도 한 번만 넣는다. 목록 항목은 진입 시
고정한다. `errors[0]`에는 `EmptyListError`가 없다.
`List<ScopeExit<CloseError>>`는 개별 닫기 결점 대신 그것들을
담은 `ScopeExit` 객체를 받는다. 연속 핸들러는 앞선 결과를 다시
검사하므로 앞선 핸들러가 새로 만든 결점도 처리할 수 있다.

`List<Error>`는 `Error`, `List<Fault>`는 `Fault`,
`List<Error | Fault>`는 둘 다 받을 수 있다. 목록에 함께 넣어도
`Fault`의 함수 내부 처리 의무는 유지된다.
[193–200번 승인](source-review.md#결점-목록의-타입과-fault-확정)

### 값을 가진 제어 이동의 자동 정리

`yield`나 `break`로 값을 전달할 때 중간 스코프를 안쪽부터 모두
정리한다. 실패한 스코프마다 `ScopeExit`를 보존해 이미 계산한
전달값과 함께 대상으로 보낸다. 대상도 종료한다면 그 정리를 마친
뒤 바깥에 결과를 전달한다. 전달식에 붙은 핸들러는 정리 전의 값을
처리하며, 이후 정리 결점은 대상 결과에 붙는 바깥 핸들러가 처리한다.

전달값 평가에 실패해 이동 자체가 시작되지 않았으면 그 이동을
이유로 정리하지 않는다. 정적 결과에는 해당 경로에서 실제로 나가는
스코프의 가능한 정리 결점을 포함한다.
[81–84·87–88번 승인](source-review.md#제어-이동-정리-승인과-continue-예제)

반복 본문을 `continue`로 벗어나면서 생긴 미처리 정리 결점은
다음 원소를 얻거나 조건을 다시 검사하기 전에 전파한다. 이미 소비한
원소와 출력은 되돌리지 않는다. 반복식 바깥 핸들러가 대체값을
내면 그 값으로 반복식을 마친다.

값 있는 `break`는 계산한 값을, 값 없는 `break;`는 성공값인
`null`을 정리 결점과 함께 보존한다. 소유 자원이 없거나 모두
정리되면 `ScopeExit`는 발생하지 않는다. 여러 자원이 있으면
하나의 정리가 실패해도 나머지를 정리한다.

도달 가능한 종료 경로에서 `ScopeExit`가 생길 수 있고 핸들러의
처리 대상이 그 결점을 제거하지 않는다면, 핸들러 뒤의 정적 결과
타입에 `ScopeExit`를 포함한다. 예를 들어 `ReadError`만 처리하는
핸들러는 가능한 `ScopeExit<CloseError>`를 결과에 남긴다.
[반복 정리 승인](source-review.md#반복-종료와-정리-결점-확정)

### 기존 결과를 유지하는 핸들러

`keep;`은 현재 핸들러가 처리하는 결점만 제거하고 핸들러를 끝낸다. 이미 있는 성공값과
같은 결과에 남은 다른 결점은 유지한다. 묶음을 처리할 때는 선택된
객체 전체를 제거한다. 해당 타입의 모든 결점을 제거했고 핸들러가
그 타입의 결점을 다시 만들지 않는다면 정적 결과에서도 제외한다. 성공값도 다른 결점도 남지 않을 수 있는 경로에서
대체값을 지정하지 않은 `keep;`은 컴파일 오류다.

`keep else 식;`은 현재 결점을 제거한 뒤 성공값과 다른 결점이 모두 없는 경우에만
식을 평가해 대체값으로 사용한다. 성공값이 있거나 다른 결점이 남으면 대체식을 평가하지
않는다. 핸들러가 `yield 식;`에 도달하면 기존 성공값의 유무와 관계없이 식을 평가한
값을 성공값으로 삼는다. 처리 대상 외의 결점은 그대로 남는다.
[결정 근거](source-review.md#기존-결과를-유지하는-핸들러)

`result`의 타입이 `Integer32 ! ScopeExit<CloseError>, ReadError`이고, 읽기와 닫기가
모두 실패해 성공값 없이 두 결점이 있다고 가정한다.

```schepfung
let afterClose = result handle (_: ScopeExit<CloseError>) {
    keep else 7;
};

let number: Integer32 = afterClose handle (_: ReadError) {
    keep else 0;
};

print(number);
```

첫 핸들러가 닫기 결점을 제거한 뒤에도 `ReadError`가 남아 있으므로 `7`은 평가되지
않는다. 두 번째 핸들러가 `ReadError`를 제거하면 성공값과 결점이 모두 없으므로
`0`을 평가해 출력한다.

같은 입력에서 첫 핸들러만 아래처럼 바꾸면 `afterClose`에는 대체값 `7`과 `ReadError`가
함께 남는다. 두 번째 핸들러는 `7`을 보존하므로 출력은 `7`이다. 첫 핸들러에 진입할 때 이미
성공값 `5`가 있었다면 `yield 7;`은 그 값도 `7`로 대체한다.

```schepfung
let afterClose = result handle (_: ScopeExit<CloseError>) {
    yield 7;
};
```

마지막 결점인 `ReadError`를 처리하고 다음 문장으로 진행하려면 `Integer32` 성공값이
있어야 한다. 위 예제의 마지막 핸들러는 `afterClose`에 성공값이 이미 있으면 그 값을
보존하고, 성공값이 없으면 대체값 `0`을 만들어 `number: Integer32`에 넣는다.
예를 들어 `afterClose`가 `5`와 `ReadError`를 함께 갖고 있으면 `number`는 `5`다.

같은 `Integer32 ! ReadError` 타입이라도 성공값이 없을 수 있다면 아래 예는 컴파일
오류다. 마지막 결점을 제거하는 경로에서 `number`에 넣을 정수가 없을 수 있기 때문이다.

```schepfung
let number: Integer32 = afterClose handle (_: ReadError) {
    keep;
};
```

### Fault 처리

`Error | Fault` 또는 그 목록으로 받은 결점은 타입 검사로 구별해
각 범주의 규칙으로 처리한다. `List<Error>` 핸들러는 `Fault`를
남긴다. 같은 함수의 연속된 `List<Fault>` 핸들러 등으로 해결하지
않고 미처리 `Fault`를 남기면 컴파일 오류다. 결과나 목록에 담아
함수 밖으로 내보낼 수 없다. 대체값을 `yield`하거나 `keep;`을
써도 `Fault`의 재시도 또는 종료 의무는 유지된다. 가드가변 대입의
재시도는 제약을 다시 검증한다. 미처리 `Fault`가 함수를 벗어나는
경우는 해당 반환 또는 함수 끝에서 진단한다.
[201–208번 승인](source-review.md#혼합-결점의-타입-분기와-fault-처리-확정)


`Defect`는 두 결점 범주를 함께 가리키는 타입 합집합
`Fault | Error`다. 합집합으로 묶어도 `Fault`에 적용되는 처리 의무와
함수 반환 제한은 유지된다.
[확정 근거](source-review.md#defect-결점-범주의-합집합)

혼합 타입 `Fault | Error`로 결점을 받았으면 먼저 타입을 검사해
`Error` 분기로 좁힌 뒤 일반 오류 복구를 적용한다. 목록에서 한
항목의 타입을 확인해도 다른 항목의 타입은 바뀌지 않는다. 식이
`Fault`를 낼 가능성을 표시할 수 있지만, 함수 반환 계약으로
`Fault`를 밖에 전달하거나 일반 컨테이너에 넣어 반환할 수 없다.
재시도가 다시 실패하면 새 `Fault`를 처리해야 한다.
[209–216번 승인](source-review.md#fault-좁히기와-대입-후보-재시도)

`Fault`의 핸들러는 실패한 작업을 재시도하거나 해당 제어 흐름을 종료해야 한다. 진단 메시지를 출력하고 그대로 다음 문장으로 진행하는 것은 처리 의무를 충족하지 않는다 (명세 검토 대화).

`Fault`는 함수의 반환값으로 호출자에게 넘길 수 없다. 함수 안에서 발생한 `Fault`는 그 함수 안에서 재시도하거나 해당 제어 흐름을 종료하여 처리한다. 함수의 반환 계약에 결점을 명시해 호출자에게 전파하는 규칙은 일반 `Error`에 적용한다 (명세 검토 대화).

```text
let maximum: GuardedMutual<Integer> = 100;
let Limited = Integer.where((x) => x <= maximum);
let number: Limited = 80;

maximum = 50 handle {
    print("한도를 낮출 수 없습니다.");
};  // 오류: Fault가 발생한 경로에서 재시도나 종료 없이 진행함
```

이 예에서 실패한 대입은 확정되지 않아 `maximum`의 기존 값이 유지된다. 이 원자성 보장과 별개로 핸들러의 처리 의무가 적용된다. 후보 값을 바꿔 같은 변수에 다시 대입하는 것도 재시도다. 재대입이 성공하면 새 값이 확정되고 이후 문장으로 진행할 수 있다 (명세 검토 대화). [동적 제약](memory.md#동적-제약)

```text
let maximum: GuardedMutual<Integer> = 100;
let Limited = Integer.where((x) => x <= maximum);
let number: Limited = 80;

maximum = 50 handle {
    maximum = 85 handle quit;
};

print(maximum);  // 85
```

단일 가드가변 대입의 `Fault` 핸들러가 `yield`로 새 값을 주면,
그 값을 후보로 같은 대입을 다시 검증한다. 다음 예에서는 변경에
실패한 시점에 기존 3을 읽고, 후보 1의 재검증이 성공한 뒤 1을 읽는다.

```schepfung
let minimum: GuardedMutual<Integer32> = 3;
let LimitedInteger32 = Integer32 > minimum;
let limitedInteger: LimitedInteger32 = 5;

minimum = 50 handle {
    printLine(minimum);  // 3
    yield 1;
};

printLine(minimum);  // 1
```

단일 대입의 `Fault` 경로에서 `yield`는 같은 대입을 다시 시도할
후보 값을 제공한다. 동시 대입에서는 원래 대상 순서대로 후보를 담은
튜플을 제공하며 전부 검증한 경우만 함께 반영한다. 검증이 성공한
대입식은 최종 저장값을 반환한다. 재검증에서 생긴 새 `Fault`가
현재 핸들러를 자동으로 반복시키지는 않는다. 혼합 핸들러에서는
결점 범주를 좁힌 뒤 `Error` 대체값 또는 `Fault` 재시도 후보를
제공한다. 명시적 후보 제공은 한 번의 재시도를 요청한다. 재시도는 대상 식을
각각 한 번 다시 평가하고, 최초 오른쪽 식은 다시 실행하지 않는다.
후보 계산이 실패하면 재대입은 시작하지 않고 원래 `Fault`의 처리
의무가 남는다. 대상 재평가가 실패하면 이후 대상 평가와 검증을
중단한다. 이미 발생한 부작용은 되돌리지 않는다.

`minimum = 50 !! 3;`은 먼저 후보 50을 검증한다. 검증이 실패하면
`!!`의 후보 3으로 같은 대입을 재시도해 검증한다. 최초 검증 성공 시
대체 후보는 평가하지 않는다. 재시도에서는 기존 대입의 평가 순서를 적용한다. 최초 대입의
오른쪽 식은 다시 실행하지 않는다. 여러 번의 재시도는 명시적
제어 흐름으로 표현한다.
[대입 재시도 검토](source-review.md#대입-재시도의-승인과-평가-질문)

실패한 동시 대입을 재시도하려면 원래 대상 전체를 다시 하나의 동시 대입으로 갱신해야 한다. 대상 일부만 대입하면 그 대입이 성공해도 원래 `Fault`의 처리 의무는 남는다 (명세 검토 대화).

```text
let minimum: GuardedMutual<Integer> = 0;
let maximum: GuardedMutual<Integer> = 100;
let Limited = Integer.where((x) => minimum <= x && x <= maximum);
let number: Limited = 90;

minimum, maximum = (20, 80) handle {
    minimum = 10 handle quit;
};  // 오류: maximum을 포함한 동시 대입을 재시도하지 않음
```

위 예에서 핸들러를 아래처럼 바꾸면, 두 후보를 함께 다시 검사한다. `number`의 값 90은 후보 범위에 들어가므로 재시도 후 `10 95`가 출력된다.

```text
minimum, maximum = (20, 80) handle {
    minimum, maximum = (10, 95) handle quit;
};

print("${minimum} ${maximum}");  // 10 95
```

재시도의 대상은 대입에 적힌 이름이 아니라 실제로 갱신하는 저장 공간으로 판정한다. 아래에서 `lower`와 `upper`는 각각 원래 대입 대상의 별칭이므로, 두 별칭을 함께 갱신하는 대입도 재시도다 (명세 검토 대화).

```text
let &lower = &minimum;
let &upper = &maximum;

minimum, maximum = (20, 80) handle {
    lower, upper = (10, 95) handle quit;
};
```

대입 대상의 동일성을 컴파일러가 미리 확정할 수 없으면 런타임에 실제 저장 공간을 비교한다. 재시도의 오른쪽 식을 평가하기 전에 원래 대상 전체와 일치하는지 확인한다. 일치할 때만 오른쪽 식을 왼쪽부터 각각 한 번씩 평가한다. 일치하지 않으면 오른쪽 식을 평가하지 않고, 저장값을 갱신하지 않으며 원래 `Fault`가 처리되지 않은 상태로 남는다 (명세 검토 대화).

예를 들어 `minimum, *target = (10, 95)`을 `minimum, maximum`에 대한 동시 대입의 재시도로 사용한다면, `target`이 `maximum`의 저장 공간을 가리킬 때만 재시도할 수 있다. `target`이 다른 저장 공간을 가리키면 두 대상 모두 갱신하지 않는다.

```text
let reportAndReturn = function(n: Integer): Integer {
    print("${n}을 제안합니다.");
    return n;
};

minimum, maximum = (20, 80) handle {
    minimum, *target = (10, reportAndReturn(95)) handle quit;
};
```

위 예에서 원래 대입이 실패하고 `target`이 `maximum`의 저장 공간을 가리키지 않으면 `reportAndReturn(95)`는 호출되지 않는다. 대상이 일치하면 오른쪽 식 `10`과 `reportAndReturn(95)`를 그 순서대로 평가한다.

### 연속 핸들러

괄호 밖의 끝 `handle`은 앞의 이항식이나 `if` 표현식 전체에 붙는다. 아래에서 `H`는 핸들러를 나타내는 자리표시자다. [확정 근거](source-review.md#handle과-compile의-식-범위)

| 표기 | 결합 |
| --- | --- |
| `a + f() handle H` | `(a + f()) handle H` |
| `if ready then f() else g() handle H` | `(if ready then f() else g()) handle H` |

여러 `handle`을 붙이면 왼쪽부터 적용한다. 각 핸들러는 바로 앞 식의 결과를 처리한다. 그 결과의 결점에는 앞에서 처리하지 않은 기존 결점과 복구 스코프가 새로 반환할 수 있는 결점이 포함된다 (명세 검토 대화).

```text
let number = Integer.from(input())
    handle (_: InvalidValueError) {
        yield readBackupNumber();  // Integer ! FileNotFoundError
    }
    handle (_: FileNotFoundError) {
        yield 0;
    };
```

첫 번째 핸들러 뒤의 타입은 `Integer ! FileNotFoundError`다. 두 번째 핸들러는 새 결점인 `FileNotFoundError`를 처리하고 정수 `0`을 반환한다. 전체 식의 최종 타입은 `Integer`이며, `number is Integer`가 성립한다.

복구 스코프에서 결점이 다시 발생하면 일반 결점 전파 규칙을 적용한다. 처리되지 않은 결점은 적용 가능한 바깥 핸들러로 전달한다. 연속해서 붙은 다음 `handle`은 앞선 핸들러의 결과를 감싸는 바깥 핸들러다. 연속된 핸들러가 없으면 평가를 감싸는 바깥의 적용 가능한 핸들러로 전달한다. 같은 종류의 결점이 다시 발생해도 현재 핸들러를 자동으로 반복 실행하지 않는다. [확정 근거](source-review.md#핸들러에서-다시-발생한-결점)

```text
let number = Integer.from(input())
    handle (_: InvalidValueError) {
        yield Integer.from(input());
    }
    handle (_: InvalidValueError) {
        yield 0;
    };
```

첫 입력이 잘못되면 첫 번째 핸들러가 입력을 한 번 더 받는다. 두 번째 입력도 잘못되면 두 번째 핸들러가 실행되어 `number`가 `0`으로 초기화된다.

## 대입의 핸들러 범위

- `let result = f() + g() handle { ... };`의 끝 핸들러는 `=`를 포함한 초기화 전체에 붙는다. 덧셈과 초기화가 성공하면 `result`에 덧셈의 결과가 들어간다. `let result = (f() + g() handle { ... });`에서는 핸들러가 덧셈에 붙으며, 초기화는 괄호 안의 식이 낸 결과를 받는다. [확정 근거](source-review.md#값-스코프의-이름과-yield-대상)
- 단일 대입과 동시 대입 모두에서 괄호 바깥의 끝 `handle`은 대입 전체에 적용된다. 동시 대입의 오른쪽 식 목록을 감싸는 괄호는 선택이다. 전체 핸들러는 오른쪽 식의 처리되지 않은 오류와 대입 검증 오류를 처리할 수 있다.
- 오른쪽 식 자체의 오류를 따로 처리하려면 괄호 안에서 해당 식 바로 뒤에 `handle`을 붙인다. 식과 핸들러만 괄호로 감싸거나, 오른쪽 식 목록을 괄호로 감싼 뒤 목록 내부에서 해당 식에 핸들러를 붙일 수 있다. 내부 핸들러에서 후보 값을 제공하면 대입 평가를 이어 간다. 외부 핸들러에는 남은 오른쪽 식의 결점과 대입 자체의 결점이 전달될 수 있다 (명세 검토 대화).

```text
a, b = f(), (g() handle {}) handle {};
```

이 구문 예제에서 괄호 안의 핸들러는 `g()`에 적용하고, 마지막 핸들러는 대입 전체에 적용한다. 빈 블록은 핸들러 위치를 보여 주는 자리표시자다.

```text
minimum, maximum = (Integer.from("oops"), reportAndReturn(80)) handle {
    print("대입 실패");
};
```

`Integer.from("oops")`가 실패하면 `reportAndReturn(80)`은 평가되지 않고, 외부 핸들러에서 `대입 실패`만 출력한다.

```text
minimum, maximum = (
    Integer.from("oops") handle { yield 20; },
    reportAndReturn(80)
) handle {
    print("대입 실패");
};
```

첫 식의 내부 핸들러가 후보 값 20을 제공하므로 두 번째 식을 평가한다. 후보 상태가 제약에 어긋나면 외부 핸들러가 실행된다.

```text
minimum = Integer.from("oops") handle {
    print("대입 실패");
};

minimum = (Integer.from("oops") handle { yield 20; }) handle {
    print("대입 실패");
};
```

첫 단일 대입에서는 변환 오류가 전체 핸들러로 전달된다. 둘째에서는 내부 핸들러가 변환 오류를 처리한 뒤 대입을 시도한다.

```text
let outer = scope recovery {
    let result = (f() + g() handle {
        yield errorable to recovery;
    });
    yield 0;
};
```

덧셈이 성공해 초기화가 끝나면 `result`에 합을 저장하고 `outer`에 `0`을 전달한다. 덧셈의 결점으로 핸들러가 실행되면 [대상을 지정한 yield](syntax.md#이름-있는-값-스코프)가 `recovery`를 즉시 종료하므로 `result`의 초기화와 마지막 `yield 0;`를 건너뛴다. 이 경로에서 `outer`는 `errorable`이 제공한 결과를 받는다.

## 미확정 제안

- 입력이 올바를 때까지 반복하는 `get_int()`는 초기 구상이다 (§7). §19의 암묵적 기본 처리기는 채택되지 않았다. `Fault`의 구체적인 타입 표기는 미정이다.
- 모든 산술 오류를 실행 전에 증명으로 제거하는 정책, 파일 I/O 실패의 구체적 표현 및 EOF 처리 방식은 확정되지 않았다.

## 미해결 문제

- 별도의 `exit` 문법은 후속 범위다.
- Core 1에는 별도의 `try/catch`를 두지 않는다. [연산자와 처리 구문 승인](source-review.md#비교-결합과-처리-구문-확정)

# Bộ test MKA bằng CAPL

CAPL Test Module cho Vector CANoe 18, kiểm tra MACsec Key Agreement (MKA) của một ECU dùng CAK/CKN cài sẵn, theo IEEE 802.1X-2020. Tester đóng vai thiết bị MKA thứ hai trên link. Có 54 test case trong 7 nhóm.

> **Trạng thái:** đã compile không lỗi bằng CANoe Server Edition 19 SP6 (cả Test Module và Test Unit). Chưa compile bằng CANoe 18, chưa chạy trong CANoe và chưa chạy với ECU thật.

## Khóa CAK/CKN

**Không commit khóa thật.** Repo chỉ chứa `capl/MKA_Keys.template.cin` với giá trị giữ chỗ. Copy file này thành `capl/MKA_Keys.cin` rồi điền khóa vào bản copy. Git bỏ qua `MKA_Keys.cin`.

Report cũng không ghi CAK, khóa dẫn xuất hay SAK.

## Chạy trong CANoe

1. Tạo `capl/MKA_Keys.cin` như trên và chỉnh `capl/MKA_Config.cin` theo ECU (kênh, cipher suite, priority...).
2. Nối cổng Ethernet của interface trực tiếp với ECU. Tester phải là thiết bị duy nhất ở đầu kia của link.
3. Tắt MACsec/MKA có sẵn của CANoe trên cổng này nếu đang bật.
4. Trong Test Setup, thêm một CAPL Test Module vào mạng Ethernet, chọn `capl/MKA_Conformance.can` rồi compile. Cần Option Ethernet.
5. Lần đầu, đặt 7 tham số `cfgRunFormat` … `cfgRunRobustness` về 0 để chỉ chạy TC_MKA_1_01. Khi test này pass, đặt lại về 1 và chạy cả bộ (khoảng 14 phút).

## Build và chạy từ VS Code (Test Unit)

Cần CANoe Server Edition và extension Vector CANoe. Build không cần license. Khi chạy, bản 19 đòi license `CANoe /pro SE` và `CANoe /pro SE Option Basic ETH`.

1. Tạo `capl/MKA_Keys.cin` như trên. Thiếu file này thì build báo lỗi.
2. Mở thư mục repo trong VS Code. Trong khung CANoe, chọn toolset, `venvironment.yaml`, scenario và `MKA.vtestunit.yaml`.
3. Chạy **Tasks: Run Build Task** để build, rồi chạy test từ Test Explorer.

| Scenario | Ý nghĩa |
| --- | --- |
| `simulation` | Không dùng phần cứng. Chưa có ECU mô phỏng nên TC_MKA_1_01 fail và các test còn lại bị skip là đúng |
| `hardware` | Gửi frame tới ECU thật qua interface Vector. Trong Vector Hardware Manager, tạo mạng `MKA` với port `Tester` |

Build bằng dòng lệnh, với `Exec64` của bản Server Edition trong `PATH`:

```sh
environment-make venvironment.yaml -s simulation -o build
test-unit-make MKA.vtestunit.yaml -e build/simulation.venvironment -o build
canoe-se build/simulation.venvironment --test-unit build/MKA.vtestunit -o build
```

- Server Edition chỉ chạy Ethernet ở chế độ network-based. Phần gửi, nhận và bật tắt link theo port mới được compile, chưa được chạy thử.
- Test Unit bỏ qua các tham số `cfgRun...`. Hãy chọn test trong Test Explorer.
- **File build chứa khóa.** Đừng gửi thư mục `.vector`, `*.venvironment` hay `*.vtestunit` cho người khác. Git đã bỏ qua chúng.

## Cấu trúc

| File | Nội dung |
| --- | --- |
| `capl/MKA_Conformance.can` | Test Module cho CANoe desktop: `MainTest` |
| `capl/MKA_TestUnit.can` | Test Unit cho Server Edition và VS Code |
| `capl/MKA_TestCases.cin` | 54 test case, dùng chung cho cả hai |
| `MKA.vtestunit.yaml`, `MKA.vtesttree.yaml` | Mô tả Test Unit và thứ tự test |
| `venvironment.yaml` | Môi trường mô phỏng và phần cứng |
| `capl/MKA_Protocol.cin` | Giải mã MKPDU, tester đóng vai MKA, chèn lỗi, truy cập bus |
| `capl/MKA_Crypto.cin` | AES, CMAC, KDF, Key Wrap viết bằng CAPL, không cần DLL |
| `capl/MKA_Config.cin` | Mọi tham số phụ thuộc bench và ECU |
| `capl/MKA_Keys.template.cin` | Mẫu cho file khóa |
| `selftest/` | Chạy bộ test trên Linux, không cần CANoe |

| Nhóm | Nội dung | Số test |
| --- | --- | --- |
| 1 | Định dạng MKPDU | 6 |
| 2 | Quản lý peer | 8 |
| 3 | Kiểm tra MKPDU nhận được | 15 |
| 4 | Bầu chọn Key Server | 4 |
| 5 | ECU là Key Server | 5 |
| 6 | ECU là Key Client | 12 |
| 7 | Độ bền và thời gian | 4 |

Điều khoản của từng test nằm trong `TestCaseDescription`. Số điều khoản chưa được đối chiếu với văn bản chuẩn gốc.

## Self-test khi sửa code

`selftest/` dịch CAPL sang C++, kiểm tra một số quy tắc riêng của CAPL và chạy với hai bản MKA mã nguồn mở đóng vai ECU. Cần Linux, Python 3, gcc/g++ và OpenSSL dev. Tải source của hai bản MKA riêng, repo này không kèm chúng.

```sh
selftest/build.sh <thư mục source wpa_supplicant 2.11>
selftest/run_all.sh        # thiết bị đúng: fail=0; 31 thiết bị bị cài lỗi: fail>0

selftest/build_technica.sh <thư mục source MKAdaemon, commit 23c987f>
selftest/run_technica.sh   # chỉ TC 3_12 fail
```

MKAdaemon (Technica Engineering) theo GPLv2 hoặc giấy phép thương mại. Đừng chép code của họ vào repo này nếu chưa cân nhắc giấy phép.

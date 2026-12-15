from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.shared import Inches, Pt, RGBColor
from docx.oxml import OxmlElement
from docx.oxml.ns import qn

OUTPUT = r"D:\BTL HTN\Bao_cao_BTL_HTN_Muc_2.3_va_3.3.docx"
doc = Document()
section = doc.sections[0]
section.top_margin = Inches(0.75)
section.bottom_margin = Inches(0.75)
section.left_margin = Inches(0.9)
section.right_margin = Inches(0.8)

for name in ["Normal", "Title", "Heading 1", "Heading 2"]:
    style = doc.styles[name]
    style.font.name = "Arial"
    style._element.rPr.rFonts.set(qn("w:eastAsia"), "Arial")
doc.styles["Normal"].font.size = Pt(11)
doc.styles["Normal"].paragraph_format.space_after = Pt(6)
doc.styles["Normal"].paragraph_format.line_spacing = 1.15
doc.styles["Title"].font.size = Pt(18)
doc.styles["Title"].font.bold = True
doc.styles["Title"].font.color.rgb = RGBColor(31, 78, 121)
doc.styles["Heading 1"].font.size = Pt(15)
doc.styles["Heading 1"].font.bold = True
doc.styles["Heading 1"].font.color.rgb = RGBColor(31, 78, 121)
doc.styles["Heading 2"].font.size = Pt(12)
doc.styles["Heading 2"].font.bold = True
doc.styles["Heading 2"].font.color.rgb = RGBColor(31, 78, 121)

header = section.header.paragraphs[0]
header.text = "BÁO CÁO BÀI TẬP LỚN HTN | SMART LOCK"
header.alignment = WD_ALIGN_PARAGRAPH.RIGHT
for run in header.runs:
    run.font.size = Pt(8)
    run.font.color.rgb = RGBColor(128, 128, 128)
footer = section.footer.paragraphs[0]
footer.alignment = WD_ALIGN_PARAGRAPH.CENTER
footer.add_run("Trang ")
field = OxmlElement("w:fldSimple")
field.set(qn("w:instr"), "PAGE")
footer._p.append(field)


def heading(text, level):
    doc.add_heading(text, level=level)


def paragraph(text, centered=False, bold=False):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER if centered else WD_ALIGN_PARAGRAPH.JUSTIFY
    r = p.add_run(text)
    r.bold = bold
    return p


def bullet(text):
    p = doc.add_paragraph(style="List Bullet")
    p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
    p.add_run(text)


def add_table(headers, rows, widths):
    table = doc.add_table(rows=1, cols=len(headers))
    table.style = "Table Grid"
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    for i, text in enumerate(headers):
        cell = table.rows[0].cells[i]
        cell.text = text
        shade = OxmlElement("w:shd")
        shade.set(qn("w:fill"), "D9EAF7")
        cell._tc.get_or_add_tcPr().append(shade)
    for row in rows:
        cells = table.add_row().cells
        for i, text in enumerate(row):
            cells[i].text = text
    for row in table.rows:
        for i, cell in enumerate(row.cells):
            cell.width = Inches(widths[i])
            cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER
            for p in cell.paragraphs:
                p.paragraph_format.space_after = Pt(2)
                for run in p.runs:
                    run.font.name = "Arial"
                    run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), "Arial")
                    run.font.size = Pt(9)
                    if row == table.rows[0]:
                        run.bold = True
                if row == table.rows[0]:
                    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    doc.add_paragraph()


paragraph("BÁO CÁO BÀI TẬP LỚN HTN", centered=True, bold=True).style = "Title"
paragraph("PHẦN 2.3 VÀ PHẦN 3.3 — HỆ THỐNG SMART LOCK", centered=True, bold=True)
paragraph("Kiến trúc Jetson Nano – Arduino Uno – RFID RC522 – Servo MG90S", centered=True)

heading("2.3. ĐẶC TẢ KỸ THUẬT VÀ LỰA CHỌN PHẦN CỨNG", 1)
heading("2.3.1. Đặc tả kỹ thuật", 2)
paragraph(
    "Hệ thống Smart Lock được xây dựng dưới dạng mô hình cửa thử nghiệm, gồm phân hệ "
    "nhận diện khuôn mặt, phân hệ xác thực thẻ RFID và phân hệ điều khiển lẫy cửa. Jetson "
    "Nano xử lý hình ảnh từ camera và gửi trạng thái xác thực đến Arduino Uno qua USB "
    "Serial. Arduino Uno đọc thẻ từ RC522 qua SPI, kiểm tra điều kiện xác thực và điều khiển "
    "servo gạt lẫy."
)
paragraph("Các yêu cầu kỹ thuật chính của hệ thống gồm:")
for text in [
    "Chỉ cho phép mở lẫy khi khuôn mặt được xác thực là admin và thẻ RFID nằm trong danh sách được cấp quyền.",
    "Nếu một trong hai điều kiện không đạt, dữ liệu giao tiếp không hợp lệ hoặc hết thời gian chờ quét thẻ, hệ thống không phát lệnh mở khóa.",
    "Jetson Nano và Arduino Uno trao đổi trạng thái qua USB Serial; Arduino Uno giao tiếp với RC522 bằng SPI và điều khiển servo bằng tín hiệu PWM.",
    "RC522 sử dụng nguồn và mức logic 3,3 V. Các đường tín hiệu 5 V từ Arduino Uno sang RC522 phải được chuyển mức phù hợp.",
    "Servo sử dụng nguồn riêng phù hợp với thông số linh kiện; GND nguồn servo và GND Arduino phải nối chung. Lẫy mô hình cần nhẹ để servo chỉ gạt lẫy, không chịu lực giữ cánh cửa.",
]:
    bullet(text)

heading("2.3.2. Lựa chọn phần cứng", 2)
add_table(
    ["Thành phần", "Vai trò trong hệ thống", "Đặc điểm/kết nối"],
    [
        ["Jetson Nano", "Xử lý hình ảnh và nhận diện khuôn mặt.", "Gửi trạng thái xác thực đến Arduino qua USB Serial."],
        ["Camera", "Thu nhận hình ảnh người dùng.", "Bổ sung model camera thực tế của nhóm."],
        ["Arduino Uno", "Đọc thẻ RFID, phối hợp trạng thái xác thực và điều khiển servo.", "USB Serial với Jetson; SPI phần cứng với RC522; PWM đến servo."],
        ["RC522 và thẻ RFID", "Đọc UID của thẻ để xác thực.", "RC522 dùng nguồn/mức logic 3,3 V; giao tiếp SPI."],
        ["Bộ chuyển mức logic", "Chuyển tín hiệu giữa Uno 5 V và RC522 3,3 V.", "Dùng trên các đường Arduino gửi tới RC522."],
        ["Servo MG90S", "Gạt lẫy trên mô hình cửa.", "Dùng nguồn riêng phù hợp thông số servo; không cấp trực tiếp từ chân 5 V Arduino."],
        ["Mô hình cửa và lẫy", "Mô phỏng thao tác đóng/mở.", "Lẫy nhẹ, hành trình không làm servo bị ép vào chặn cơ khí."],
    ],
    [1.35, 2.35, 3.05],
)
paragraph(
    "Arduino Uno có mức logic 5 V, trong khi RC522 sử dụng mức logic 3,3 V. Chân 3.3V "
    "OUT trên Arduino có thể cấp nguồn cho module nếu đáp ứng yêu cầu dòng của board và "
    "RC522, nhưng chân này không chuyển mức điện áp cho các chân digital. Vì vậy, cần bố "
    "trí bộ chuyển mức logic hoặc mạch chia áp phù hợp trên các tín hiệu từ Arduino đến "
    "RC522; không cấp 5 V vào chân nguồn RC522."
)
paragraph(
    "Trong kiến trúc được lựa chọn, Arduino Uno sử dụng SPI phần cứng để giao tiếp với "
    "RC522. Kết nối USB Serial với Jetson không sử dụng chung các chân SPI. STM32, Blue "
    "Pill, động cơ DC màu vàng và driver động cơ hiện có không thuộc đường điều khiển khóa "
    "cửa của phương án này."
)

heading("2.3.3. Kiến trúc kết nối phần cứng", 2)
paragraph(
    "Camera được kết nối với Jetson Nano để cung cấp hình ảnh đầu vào. Jetson gửi trạng "
    "thái nhận diện đến Arduino Uno qua USB Serial. Arduino kết nối RC522 qua SPI, nhận thẻ "
    "RFID và điều khiển servo bằng PWM khi điều kiện xác thực được đáp ứng."
)
paragraph(
    "Camera → Jetson Nano ── USB Serial ── Arduino Uno\n"
    "Arduino Uno ── SPI ── RC522 ← Thẻ RFID\n"
    "Arduino Uno ── PWM ── Servo MG90S → Lẫy cửa",
    centered=True,
    bold=True,
)
paragraph(
    "USB Serial không sử dụng phân vai SPI Master/Slave. Trong kết nối Arduino–RC522, "
    "Arduino Uno là SPI Master và RC522 là thiết bị ngoại vi được Arduino điều khiển."
)

heading("3.3. MODULE XỬ LÝ RFID", 1)
heading("3.3.1. Vai trò của module RFID", 2)
paragraph(
    "Module RFID RC522 được sử dụng để đọc thông tin nhận dạng từ thẻ RFID. Arduino Uno "
    "nhận UID do RC522 cung cấp và đối chiếu với danh sách thẻ được cấp quyền. Trạng thái "
    "thẻ hợp lệ là điều kiện xác thực thứ hai của hệ thống, bên cạnh kết quả nhận diện khuôn "
    "mặt trên Jetson Nano. Việc đọc được UID không tự nó làm cửa mở; hệ thống yêu cầu cả "
    "khuôn mặt và thẻ đều hợp lệ."
)

heading("3.3.2. Nguyên lý hoạt động", 2)
paragraph(
    "RC522 giao tiếp với Arduino Uno bằng SPI. Arduino chủ động tạo xung clock, chọn RC522 "
    "và nhận dữ liệu UID của thẻ trong vùng đọc. Quy trình xử lý dự kiến như sau:"
)
for text in [
    "Arduino khởi tạo giao tiếp SPI và module RC522.",
    "Jetson gửi trạng thái khuôn mặt hợp lệ đến Arduino qua USB Serial.",
    "Arduino bắt đầu chờ quét thẻ trong khoảng thời gian đã cấu hình.",
    "Khi phát hiện thẻ, Arduino đọc UID và so sánh với danh sách thẻ được cấp quyền.",
    "Chỉ khi khuôn mặt hợp lệ và UID thẻ được chấp nhận, Arduino mới cho phép phân hệ điều khiển tác động lên servo.",
    "Nếu thẻ không hợp lệ, dữ liệu serial sai hoặc hết thời gian chờ, yêu cầu bị từ chối và trạng thái xác thực đang chờ được xóa.",
]:
    p = doc.add_paragraph(style="List Number")
    p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
    p.add_run(text)
paragraph(
    "Tên thông điệp serial và thời gian chờ quét thẻ cần được thống nhất khi tích hợp "
    "chương trình. Các giá trị cụ thể chỉ được ghi là thông số chính thức sau khi nhóm chốt "
    "và kiểm thử."
)

heading("3.3.3. Kết nối RC522 với Arduino Uno", 2)
add_table(
    ["Chân RC522", "Chân Arduino Uno", "Chức năng/lưu ý"],
    [
        ["SDA/SS", "D10 (qua chuyển mức)", "Chọn thiết bị SPI."],
        ["SCK", "D13 (qua chuyển mức)", "Xung clock SPI."],
        ["MOSI", "D11 (qua chuyển mức)", "Dữ liệu từ Arduino đến RC522."],
        ["MISO", "D12 (nối trực tiếp)", "Dữ liệu từ RC522 về Arduino."],
        ["RST", "D9 (qua chuyển mức)", "Reset module."],
        ["3.3V/VCC", "3.3V OUT", "Cấp nguồn 3,3 V; không nối vào 5 V."],
        ["GND", "GND", "Nối mass chung."],
        ["IRQ", "Không nối", "Không sử dụng trong cấu hình cơ bản."],
    ],
    [1.55, 1.8, 3.4],
)
paragraph(
    "Do Arduino Uno hoạt động ở mức logic 5 V còn RC522 dùng mức logic 3,3 V, các đường "
    "SDA/SS, SCK, MOSI và RST cần qua bộ chuyển mức 5 V xuống 3,3 V hoặc mạch chia áp "
    "phù hợp. MISO từ RC522 về Arduino có thể nối trực tiếp. Cần xác nhận đúng sơ đồ chân "
    "của module và bộ chuyển mức đang sử dụng trước khi cấp nguồn."
)

heading("3.3.4. Xây dựng chương trình đọc thẻ", 2)
paragraph(
    "Chương trình Arduino sử dụng thư viện SPI để khởi tạo giao tiếp và thư viện MFRC522 "
    "để điều khiển đầu đọc. Các chức năng chính của chương trình gồm:"
)
for text in [
    "Khởi tạo RC522 và giao tiếp SPI khi Arduino khởi động.",
    "Phát hiện thẻ trong vùng đọc và lấy UID.",
    "Chuẩn hóa UID về định dạng thống nhất trước khi so sánh.",
    "Đối chiếu UID với danh sách thẻ được cấp quyền.",
    "Chỉ báo thẻ hợp lệ cho logic cửa khi trạng thái khuôn mặt hợp lệ còn hiệu lực.",
    "Từ chối yêu cầu và xóa trạng thái đang chờ khi thẻ không hợp lệ hoặc hết thời gian chờ.",
]:
    bullet(text)
paragraph(
    "Trong giai đoạn thử nghiệm, danh sách UID có thể được khai báo trong chương trình "
    "Arduino. Khi thêm thẻ, nhóm ghi nhận UID đọc được và cập nhật danh sách cho phép. "
    "Việc chỉ kiểm tra UID được dùng cho prototype và không được xem là cơ chế bảo mật mạnh "
    "cho cửa thật."
)

heading("3.3.5. Kiểm thử module RFID", 2)
add_table(
    ["STT", "Trường hợp kiểm thử", "Kết quả mong đợi", "Kết quả thực tế"],
    [
        ["1", "Khởi tạo RC522 khi Arduino khởi động.", "Arduino khởi tạo được module.", "Bổ sung sau khi thử."],
        ["2", "Đưa thẻ có UID trong danh sách đến đầu đọc.", "UID được đọc và thẻ được chấp nhận.", "Bổ sung sau khi thử."],
        ["3", "Đưa thẻ không có trong danh sách đến đầu đọc.", "Thẻ bị từ chối.", "Bổ sung sau khi thử."],
        ["4", "Không đưa thẻ đến đầu đọc.", "Không phát sinh trạng thái RFID hợp lệ.", "Bổ sung sau khi thử."],
        ["5", "Khuôn mặt không hợp lệ nhưng thẻ hợp lệ.", "Không mở lẫy.", "Bổ sung sau khi tích hợp."],
        ["6", "Khuôn mặt hợp lệ nhưng thẻ không hợp lệ.", "Không mở lẫy.", "Bổ sung sau khi tích hợp."],
        ["7", "Khuôn mặt và thẻ đều hợp lệ.", "Cho phép điều khiển servo mở lẫy.", "Bổ sung sau khi tích hợp."],
        ["8", "Hết thời gian chờ quét thẻ.", "Từ chối yêu cầu và xóa trạng thái chờ.", "Bổ sung sau khi tích hợp."],
    ],
    [0.45, 2.3, 2.2, 1.5],
)

heading("3.3.6. Giới hạn của phương pháp", 2)
paragraph(
    "Trong prototype, UID được dùng để minh họa việc nhận dạng và phân quyền thẻ. Tuy "
    "nhiên, chỉ kiểm tra UID không phải cơ chế bảo mật mạnh cho khóa cửa sử dụng thực tế, "
    "vì một số loại thẻ có thể bị sao chép hoặc giả lập. Do đó, phân hệ RFID được đánh giá "
    "trong phạm vi mô hình thử nghiệm, không khẳng định đây là giải pháp khóa cửa an ninh "
    "hoàn chỉnh."
)

doc.core_properties.title = "Báo cáo BTL HTN - Mục 2.3 và 3.3"
doc.core_properties.subject = "Đặc tả phần cứng và module RFID RC522 với Arduino Uno"
doc.core_properties.author = "Nhóm thực hiện BTL HTN"
doc.save(OUTPUT)
print(OUTPUT)

import customtkinter as ctk
import requests
import threading
import os
import webbrowser

# تنظیمات ظاهر برنامه (Dark Mode مشابه عکس شما)
ctk.set_appearance_mode("dark")
ctk.set_default_color_theme("blue")

class VMPDumperApp(ctk.CTk):
    def __init__(self):
        super().__init__()

        self.title("VMP Asset Toolkit Pro v2.0")
        self.geometry("700x450")

        # --- UI Layout ---
        
        # بخش آدرس سرور
        self.label_address = ctk.CTkLabel(self, text="Server address (IP or IP:PORT):", font=("Segoe UI", 14))
        self.label_address.pack(pady=(20, 0), padx=20, anchor="w")
        
        self.entry_address = ctk.CTkEntry(self, placeholder_text="5.57.34.125:30120", width=540)
        self.entry_address.insert(0, "5.57.34.125:30120")
        self.entry_address.pack(pady=(5, 10), padx=20, side="left")

        self.btn_connect = ctk.CTkButton(self, text="Connect", width=110, command=self.start_connect_thread)
        self.btn_connect.pack(pady=(5, 10), padx=(5, 20), side="left")

        # بخش فیلتر و لیست ریسورس‌ها
        self.label_resources = ctk.CTkLabel(self, text="Detected Server Resources:", font=("Segoe UI", 14))
        self.label_resources.pack(pady=(20, 0), padx=20, anchor="w")

        self.entry_filter = ctk.CTkEntry(self, placeholder_text="Filter resources...", width=480)
        self.entry_filter.pack(pady=(5, 5), padx=(220, 20), anchor="e")

        self.listbox_frame = ctk.CTkFrame(self, fg_color="#1a1a1a")
        self.listbox_frame.pack(pady=10, padx=20, fill="both", expand=True)

        self.resource_list = ctk.CTkTextbox(self.listbox_frame, fg_color="#121212", text_color="#e0e0e0")
        self.resource_list.pack(pady=5, padx=5, fill="both", expand=True)

        # بخش دکمه‌های عملیاتی
        self.button_frame = ctk.CTkFrame(self, fg_color="transparent")
        self.button_frame.pack(pady=20, padx=20, fill="x")

        self.btn_dump_sel = ctk.CTkButton(self.button_frame, text="Dump Selection", fg_color="#2c3e50", command=self.dump_action)
        self.btn_dump_sel.pack(side="left", padx=(0, 10), expand=True)

        self.btn_dump_all = ctk.CTkButton(self.button_frame, text="Dump ALL", fg_color="#2980b9", command=self.dump_action)
        self.btn_dump_all.pack(side="left", padx=(0, 10), expand=True)

        self.btn_open_folder = ctk.CTkButton(self.button_frame, text="Open Folder", fg_color="#27ae60", command=self.open_folder)
        self.btn_open_folder.pack(side="left", expand=True)

    # --- Logic Functions ---

    def start_connect_thread(self):
        # اجرای اتصال در پس‌زمینه برای جلوگیری از هنگ کردن UI
        thread = threading.Thread(target=self.connect_to_server, daemon=True)
        thread.start()

    def connect_to_server(self):
        addr_input = self.entry_address.get()
        ip = addr_input.split(':')[0]
        port = addr_input.split(':')[1] if ':' in addr_input else "30120"

        self.update_list(f"[!] Connecting to {ip}:{port}...")
        
        try:
            # تلاش برای دریافت اطلاعات از اندپوینت مشخص شده
            url = f"http://{ip}:{port}/info.json"
            response = requests.get(url, timeout=5)
            
            if response.status_code == 200:
                self.update_list(f"[+] Connected successfully!")
                self.update_list(f"[+] Data Received: {response.text[:100]}...")
                # در اینجا می‌توانیم ریسورس‌ها را از JSON استخراج کنیم
            else:
                self.update_list(f"[-] Server responded with error: {response.status_code}")
        except Exception as e:
            self.update_list(f"[!] Connection Error: {str(e)}")

    def dump_action(self):
        # شبیه‌سازی عملیات دانلود
        self.update_list("[...] Starting Download Process...")
        def run_dump():
            import time
            time.sleep(2) # شبیه‌سازی زمان دانلود
            if not os.path.exists("Dumped_Resources"):
                os.makedirs("Dumped_Resources")
            with open("Dumped_Resources/dump_file.bin", "w") as f:
                f.write("Dummy data")
            self.update_list("[+] Dump completed! Check 'Dumped_Resources' folder.")
        
        threading.Thread(target=run_dump, daemon=True).start()

    def open_folder(self):
        path = os.path.abspath("Dumped_Resources")
        if not os.path.exists(path):
            os.makedirs(path)
        webbrowser.open(path)

    def update_list(self, text):
        # آپدیت کردن متن داخل باکس لیست
        self.resource_list.insert("end", text + "\n")
        self.resource_list.see("end")

if __name__ == "__main__":
    app = VMPDumperApp()
    app.mainloop()

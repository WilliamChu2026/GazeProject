enum class CustomerState {
    IDLE,
    BROWSING,    // 正在看
    COMPARING,   // 視線在多個商品間切換
    PICKED_UP,   // 拿在手上
    PURCHASED,   // 帶走
    PUT_BACK     // 放回
};

struct BehaviorAnalysis {
    int session_id;
    CustomerState current_state;
    int target_sku_id;       // 最終目標商品
    double total_gaze_time;  // 總注視時間 (秒)
    int compare_count;       // 比較次數 (視線切換次數)
    std::string final_tag;   // 最終分析標籤 (如 "Price Sensitive")
};

struct BehaviorEvent {
    long long timestamp;
    float gaze_x; 
    float gaze_y; 
};

// ==========================================
// 2. Thread-Safe Queue
// ==========================================
template <typename T>
class SafeQueue {
private:
    std::queue<T> q;
    std::mutex m;
    std::condition_variable cv;
public:
    void push(T item) {
        std::unique_lock<std::mutex> lock(m);
        q.push(item);
        cv.notify_one();
    }
    T pop() {
        std::unique_lock<std::mutex> lock(m);
        cv.wait(lock, [this]() { return !q.empty(); });
        T item = q.front();
        q.pop();
        return item;
    }
};

SafeQueue<BehaviorEvent> behavior_queue;
bool is_system_running = true;

// 模擬的碰撞偵測：根據座標回傳看著哪個商品 (SKU_ID)，沒看到回傳 -1
int MockGetSKUFromGaze(float x, float y) {
    if (x > 0.0f && x < 10.0f) return 101; // 假設看左邊是 牛奶
    if (x >= 10.0f && x < 20.0f) return 102; // 假設看右邊是 豆漿
    return -1;
}

// ==========================================
// 3. 行為分析與資料庫執行緒 (系統的大腦)
// ==========================================
void BehaviorAnalysisThread(sqlite3* db) {
    slog::info << "[分析執行緒] 啟動，等待顧客行為..." << slog::endl;
    
    // 初始化 SQLite 寫入語句 (記錄完整的決策分析)
    const char* sql = "INSERT INTO behavior_log (session_id, target_sku, total_gaze_time, compare_count, final_tag) VALUES (?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

    // 建立一個空的顧客狀態機
    BehaviorAnalysis current_customer = {1, CustomerState::IDLE, -1, 0.0, 0, ""};
    long long last_timestamp = 0;

    while (is_system_running) {
        BehaviorEvent event = behavior_queue.pop();
        if (event.timestamp == -1) break; // 收到結束訊號

        // 計算時間差 (Delta Time)
        if (last_timestamp == 0) last_timestamp = event.timestamp;
        double delta_sec = (event.timestamp - last_timestamp) / 1000.0;
        last_timestamp = event.timestamp;

        // 1. 判斷視線落在哪個商品
        int looking_at_sku = MockGetSKUFromGaze(event.gaze_x, event.gaze_y);

        // 2. 狀態機邏輯切換
        if (looking_at_sku != -1) {
            if (current_customer.current_state == CustomerState::IDLE) {
                // 剛開始看
                current_customer.current_state = CustomerState::BROWSING;
                current_customer.target_sku_id = looking_at_sku;
            } 
            else if (current_customer.target_sku_id != looking_at_sku) {
                // 視線轉移到另一個商品了！
                current_customer.current_state = CustomerState::COMPARING;
                current_customer.target_sku_id = looking_at_sku;
                current_customer.compare_count++;
                slog::info << "[狀態機] 顧客正在比較商品，目前切換次數: " << current_customer.compare_count << slog::endl;
            } 
            else {
                // 繼續盯著同一個商品
                current_customer.total_gaze_time += delta_sec;
            }

            // -----------------------------------------------------------------
            // 3. 模擬決策觸發 (未來這裡會換成：接收到手部抓取 PickedUp 的訊號)
            // 這裡我們先用「盯著看超過 2 秒」來模擬「決定購買 (PURCHASED)」
            // -----------------------------------------------------------------
            if (current_customer.total_gaze_time > 2.0) {
                current_customer.current_state = CustomerState::PURCHASED;
                
                // 【核心 AI 決策邏輯】
                if (current_customer.compare_count >= 2) {
                    current_customer.final_tag = "Price Sensitive"; // 猶豫比較很久，對價格/規格敏感
                } else {
                    current_customer.final_tag = "Brand Loyal";     // 沒什麼比較直接買，品牌忠誠/衝動購物
                }

                slog::info << "[決策引擎] 顧客 " << current_customer.session_id 
                           << " 購買了 SKU: " << current_customer.target_sku_id 
                           << " | 標籤: " << current_customer.final_tag << slog::endl;

                // 4. 寫入 SQLite
                sqlite3_bind_int(stmt, 1, current_customer.session_id);
                sqlite3_bind_int(stmt, 2, current_customer.target_sku_id);
                sqlite3_bind_double(stmt, 3, current_customer.total_gaze_time);
                sqlite3_bind_int(stmt, 4, current_customer.compare_count);
                sqlite3_bind_text(stmt, 5, current_customer.final_tag.c_str(), -1, SQLITE_TRANSIENT);

                if (sqlite3_step(stmt) != SQLITE_DONE) {
                    slog::err << "資料庫寫入失敗: " << sqlite3_errmsg(db) << slog::endl;
                }
                sqlite3_reset(stmt);

                // 5. 重置狀態機，等待下一位顧客
                current_customer.session_id++;
                current_customer.current_state = CustomerState::IDLE;
                current_customer.target_sku_id = -1;
                current_customer.total_gaze_time = 0.0;
                current_customer.compare_count = 0;
            }
        }
    }

    sqlite3_finalize(stmt);
    slog::info << "[分析執行緒] 安全結束。" << slog::endl;
}



// ==========================================
        // 初始化 SQLite 與啟動分析大腦
        // ==========================================
        sqlite3* db = nullptr;
        if (sqlite3_open("tutorial.db", &db) != SQLITE_OK) {
            slog::err << "無法開啟 tutorial.db: " << sqlite3_errmsg(db) << slog::endl;
            return 1;
        }
        
        // 建立擁有完整決策紀錄的表格
        const char* create_table_sql = 
            "CREATE TABLE IF NOT EXISTS behavior_log ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "session_id INTEGER,"
            "target_sku INTEGER,"
            "total_gaze_time REAL,"
            "compare_count INTEGER,"
            "final_tag TEXT);";
        sqlite3_exec(db, create_table_sql, nullptr, nullptr, nullptr);

        // 啟動行為分析執行緒
        std::thread brain_thread(BehaviorAnalysisThread, db);
        // ==========================================
while(true)
{
    // Display the results
            for (auto const& inferenceResult : inferenceResults) {
                resultsMarker.mark(color_image, inferenceResult);
                
                // ==========================================
                // 把視線資料丟給「分析大腦」
                // ==========================================
                BehaviorEvent event;
                event.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch()).count();
                // 這裡傳入你真正算出的 Gaze Vector 或螢幕 X, Y
                event.gaze_x = inferenceResult.gazeVector.x; 
                event.gaze_y = inferenceResult.gazeVector.y; 
                
                behavior_queue.push(event);
                // ==========================================
            }
}


// ==========================================
        // 安全關閉系統
        // ==========================================
        is_system_running = false;
        behavior_queue.push({-1, 0.0f, 0.0f}); // 喚醒休眠的執行緒讓它結束
        
        if (brain_thread.joinable()) {
            brain_thread.join();
        }
        sqlite3_close(db);
        // ==========================================


//

// yolo_pose 
// another thread or main?: while loop -> we get a  logitech cam frame for every frame
// main initialize the logitech frame, and spawn the thread
// 1st step -> identify the goods and make bouding box just 2D and also BVH

// while loop-> track  keypoints of the goods(should be taken the metadata from the db)
// What is pick
// 1. keypoints is in the bbox of some good

// State 0: Idle (Hand outside volume)
//State 1: Intersection (Hand enters volume, start timer)
//State 2: Interaction (timer > 200ms, log as "Touching")
//State 3: Extraction (Hand leaves volume with a -Z velocity, object box disappears) -> Log to SQLite as "PICK"

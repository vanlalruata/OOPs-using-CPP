#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <map>
#include <algorithm>

// =============================================================================
// MCA Level Problem: Design Patterns Implementation
// Problem: Implement a Plugin-based System using Factory, Strategy, and Observer Patterns
// =============================================================================

// ---------- Observer Pattern ----------
class IObserver {
public:
    virtual ~IObserver() = default;
    virtual void update(const std::string& event, const std::string& data) = 0;
};

class ISubject {
public:
    virtual ~ISubject() = default;
    virtual void attach(std::shared_ptr<IObserver> observer) = 0;
    virtual void detach(std::shared_ptr<IObserver> observer) = 0;
    virtual void notify(const std::string& event, const std::string& data) = 0;
};

class EventManager : public ISubject {
    std::vector<std::shared_ptr<IObserver>> observers_;
public:
    void attach(std::shared_ptr<IObserver> observer) override {
        observers_.push_back(observer);
    }
    
    void detach(std::shared_ptr<IObserver> observer) override {
        observers_.erase(
            std::remove(observers_.begin(), observers_.end(), observer),
            observers_.end()
        );
    }
    
    void notify(const std::string& event, const std::string& data) override {
        for (auto& obs : observers_) {
            obs->update(event, data);
        }
    }
};

class Logger : public IObserver {
public:
    void update(const std::string& event, const std::string& data) override {
        std::cout << "[LOG] Event: " << event << " | Data: " << data << std::endl;
    }
};

class Notifier : public IObserver {
public:
    void update(const std::string& event, const std::string& data) override {
        std::cout << "[NOTIFY] " << event << ": " << data << std::endl;
    }
};

// ---------- Strategy Pattern ----------
class ICompressionStrategy {
public:
    virtual ~ICompressionStrategy() = default;
    virtual std::string compress(const std::string& data) = 0;
    virtual std::string decompress(const std::string& data) = 0;
    virtual std::string getName() const = 0;
};

class ZipCompression : public ICompressionStrategy {
public:
    std::string compress(const std::string& data) override {
        return "[ZIP]" + data + "[/ZIP]";
    }
    std::string decompress(const std::string& data) override {
        return data.substr(5, data.length() - 11);
    }
    std::string getName() const override { return "ZIP"; }
};

class GzipCompression : public ICompressionStrategy {
public:
    std::string compress(const std::string& data) override {
        return "[GZIP]" + data + "[/GZIP]";
    }
    std::string decompress(const std::string& data) override {
        return data.substr(6, data.length() - 12);
    }
    std::string getName() const override { return "GZIP"; }
};

class EncryptionStrategy : public ICompressionStrategy {
public:
    std::string compress(const std::string& data) override {
        std::string encrypted = data;
        for (char& c : encrypted) c ^= 0x55;
        return "[ENCRYPTED]" + encrypted + "[/ENCRYPTED]";
    }
    std::string decompress(const std::string& data) override {
        std::string decrypted = data.substr(11, data.length() - 22);
        for (char& c : decrypted) c ^= 0x55;
        return decrypted;
    }
    std::string getName() const override { return "XOR_ENCRYPTION"; }
};

// ---------- Factory Pattern ----------
class IPlugin {
public:
    virtual ~IPlugin() = default;
    virtual std::string getName() const = 0;
    virtual void execute(const std::string& input) = 0;
    virtual void setCompressionStrategy(std::unique_ptr<ICompressionStrategy> strategy) = 0;
};

class DataProcessorPlugin : public IPlugin {
    std::string name_;
    std::unique_ptr<ICompressionStrategy> strategy_;
    std::shared_ptr<EventManager> eventManager_;
public:
    DataProcessorPlugin(const std::string& name, std::shared_ptr<EventManager> em)
        : name_(name), eventManager_(em) {
        strategy_ = std::make_unique<ZipCompression>();
    }
    
    std::string getName() const override { return name_; }
    
    void setCompressionStrategy(std::unique_ptr<ICompressionStrategy> strategy) override {
        strategy_ = std::move(strategy);
    }
    
    void execute(const std::string& input) override {
        eventManager_->notify("PLUGIN_START", name_ + " processing: " + input);
        
        std::string compressed = strategy_->compress(input);
        eventManager_->notify("COMPRESSION_DONE", strategy_->getName() + ": " + compressed);
        
        std::string decompressed = strategy_->decompress(compressed);
        eventManager_->notify("PLUGIN_COMPLETE", name_ + " result: " + decompressed);
    }
};

class PluginFactory {
    std::shared_ptr<EventManager> eventManager_;
public:
    explicit PluginFactory(std::shared_ptr<EventManager> em) : eventManager_(em) {}
    
    std::unique_ptr<IPlugin> createPlugin(const std::string& type, const std::string& name) {
        if (type == "DataProcessor") {
            return std::make_unique<DataProcessorPlugin>(name, eventManager_);
        }
        return nullptr;
    }
    
    std::unique_ptr<ICompressionStrategy> createStrategy(const std::string& type) {
        if (type == "ZIP") return std::make_unique<ZipCompression>();
        if (type == "GZIP") return std::make_unique<GzipCompression>();
        if (type == "ENCRYPT") return std::make_unique<EncryptionStrategy>();
        return std::make_unique<ZipCompression>();
    }
};

// ---------- Main Demonstration ----------
int main() {
    std::cout << "=== MCA Level: Design Patterns Demo ===\n\n";
    
    auto eventManager = std::make_shared<EventManager>();
    eventManager->attach(std::make_shared<Logger>());
    eventManager->attach(std::make_shared<Notifier>());
    
    PluginFactory factory(eventManager);
    
    auto plugin1 = factory.createPlugin("DataProcessor", "ImageProcessor");
    auto plugin2 = factory.createPlugin("DataProcessor", "TextProcessor");
    
    plugin1->setCompressionStrategy(factory.createStrategy("GZIP"));
    plugin2->setCompressionStrategy(factory.createStrategy("ENCRYPT"));
    
    std::cout << "--- Processing with ImageProcessor (GZIP) ---\n";
    plugin1->execute("RAW_IMAGE_DATA_12345");
    
    std::cout << "\n--- Processing with TextProcessor (ENCRYPT) ---\n";
    plugin2->execute("SENSITIVE_TEXT_CONTENT");
    
    std::cout << "\n=== Demo Complete ===\n";
    return 0;
}
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/int16.hpp>
#include <cstdlib>
#include <string>
#include <thread>
#include <atomic>

class BagReplayNode : public rclcpp::Node
{
public:
    BagReplayNode() : Node("bag_replay_node")
    {
        pub_ = this->create_publisher<std_msgs::msg::Int16>("/vihaan", 10);

        sub_ = this->create_subscription<std_msgs::msg::Int16>(
            "/rohan", 10,
            std::bind(&BagReplayNode::rohanCallback, this, std::placeholders::_1));

        processing_ = false;

        RCLCPP_INFO(this->get_logger(), "Bag replay node started!");
    }

private:
    void rohanCallback(const std_msgs::msg::Int16::SharedPtr msg)
    {
        if (processing_) return;  // Prevent simultaneous bag plays

        int cmd = msg->data;

        if(cmd == 1)
        {
            processing_ = true;
            std::thread(&BagReplayNode::playBag, this,
                        "~/manip_logs/logs_2025-12-26_20-13-11/rosbag",
                        1).detach();
        }
        else if(cmd == 2)
        {
            processing_ = true;
            std::thread(&BagReplayNode::playBag, this,
                        "~/manip_logs/logs_2025-12-26_20-16-23/rosbag",
                        2).detach();
        }
    }

    void playBag(const std::string &bag_path, int id)
    {
        std::string cmd = "ros2 bag play " + bag_path;
        RCLCPP_INFO(this->get_logger(), "Playing rosbag: %s", bag_path.c_str());

        // Blocking call → waits until playback finishes
        std::system(cmd.c_str());

        // Publish completion signal
        std_msgs::msg::Int16 msg;
        msg.data = id;
        pub_->publish(msg);

        RCLCPP_INFO(this->get_logger(), "Playback finished for id = %d", id);

        processing_ = false;
    }

    rclcpp::Publisher<std_msgs::msg::Int16>::SharedPtr pub_;
    rclcpp::Subscription<std_msgs::msg::Int16>::SharedPtr sub_;
    std::atomic<bool> processing_;
};


int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<BagReplayNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}




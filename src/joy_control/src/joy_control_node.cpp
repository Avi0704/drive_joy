#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int16.hpp"
#include "std_msgs/msg/float32.hpp"
#include "sensor_msgs/msg/joy.hpp"
#include <memory>
#include <algorithm>
#include <cmath>

class JoyControl : public rclcpp::Node {
public:
    JoyControl() : Node("joy_control_drive") {

        joy_subscriber_drive = this->create_subscription<sensor_msgs::msg::Joy>(
            "/joy", 10,
            std::bind(&JoyControl::joyCallback, this, std::placeholders::_1));

        drive_speed_publisher_ =
            this->create_publisher<std_msgs::msg::Int16>("/rover_cmd", 10);

        steer_publisher_ =
            this->create_publisher<std_msgs::msg::Int16>("/steer_cmd", 10);

        steer_angle_publisher_ =
            this->create_publisher<std_msgs::msg::Float32>("/steer_angle", 10);

        speed_scale_publisher_ =
            this->create_publisher<std_msgs::msg::Float32>("/speed_scale", 10);
    }

    void joyCallback(const sensor_msgs::msg::Joy::SharedPtr msg) {

        std_msgs::msg::Int16 drive_speed_msg;
        std_msgs::msg::Int16 steer_msg;
        std_msgs::msg::Float32 steer_angle_msg;
        std_msgs::msg::Float32 speed_scale_msg;

        int current_speed = 0;
        int current_steer = 0;

        /* ---------- MODE TOGGLE ---------- */
        static bool last_mode_button = false;
        bool mode_button = msg->buttons[13];

        if (mode_button && !last_mode_button) {
            ackermann_enabled = !ackermann_enabled;
            RCLCPP_INFO(
                this->get_logger(),
                ackermann_enabled ? "Ackermann ENABLED" : "Ackermann DISABLED");
        }
        last_mode_button = mode_button;

        /* ---------- DRIVE SPEED ---------- */
        if (msg->buttons[14] == 1) {
            current_speed = 0;
        }
        else if (msg->buttons[0] == 1) {
            current_speed = 8;
        }
        else if (msg->buttons[4] == 1) {
            current_speed = 7;
        }

        drive_speed_msg.data = std::abs(current_speed);
        drive_speed_publisher_->publish(drive_speed_msg);

        /* ---------- SPEED SCALE (AXIS 0) ---------- */
        float scale = msg->axes[1];
        if (std::fabs(scale) < 0.05f)
            scale = 0.0f;

        scale = std::clamp(scale, -1.0f, 1.0f);
        speed_scale_msg.data = scale;
        speed_scale_publisher_->publish(speed_scale_msg);

        /* ---------- ACKERMANN MODE ---------- */
        if (ackermann_enabled) {

            steer_msg.data = 0;
            steer_publisher_->publish(steer_msg);

            float steer_axis = msg->axes[2];
            if (std::fabs(steer_axis) < 0.05f)
                steer_angle_msg.data = 0.0f;
            else
                steer_angle_msg.data = steer_axis * 45.0f *-1;

            steer_angle_publisher_->publish(steer_angle_msg);
            return;
        }

        /* ---------- SPOT TURN MODE ---------- */
        steer_angle_msg.data = 0.0f;
        steer_angle_publisher_->publish(steer_angle_msg);

        if (!ackermann_enabled) {
            if (msg->buttons[10] == 1) {
                current_steer = 7;
            }
            else if (msg->buttons[11] == 1) {
                current_steer = 8;
            }
            else if ((msg->buttons[6] == 1) && (msg->buttons[7] == 1)) {
                current_steer = 50;
            }
            else if ((msg->buttons[9] == 1) && (msg->buttons[8] == 1)) {
                current_steer = 25;
            }
            else if (msg->buttons[9] == 1) {
                current_steer = 2;
            }
            else if (msg->buttons[7] == 1) {
                current_steer = 1;
            }
            else if (msg->buttons[6] == 1) {
                current_steer = 3;
            }
            else if (msg->buttons[8] == 1) {
                current_steer = 4;
            }
        }

        steer_msg.data = current_steer;
        steer_publisher_->publish(steer_msg);
    }

private:
    bool ackermann_enabled = true;

    rclcpp::Subscription<sensor_msgs::msg::Joy>::SharedPtr joy_subscriber_drive;

    rclcpp::Publisher<std_msgs::msg::Int16>::SharedPtr drive_speed_publisher_;
    rclcpp::Publisher<std_msgs::msg::Int16>::SharedPtr steer_publisher_;
    rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr steer_angle_publisher_;
    rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr speed_scale_publisher_;
};

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);

    auto drive_node = std::make_shared<JoyControl>();
    rclcpp::executors::MultiThreadedExecutor executor;
    executor.add_node(drive_node);
    executor.spin();

    rclcpp::shutdown();
    return 0;
}


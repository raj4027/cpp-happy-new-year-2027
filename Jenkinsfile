
pipeline {
    agent any

    options {
        timestamps()
        disableConcurrentBuilds()
    }

    stages {

        stage('Checkout') {
            steps {
                checkout scm
            }
        }

        stage('Build WebAssembly Docker Image') {
            steps {
                sh '''
                    docker build \
                      --platform linux/amd64 \
                      -t hny2027-web .
                '''
            }
        }

        stage('Export Web Files') {
            steps {
                sh '''
                    set -eu

                    rm -rf dist
                    mkdir -p dist

                    docker rm -f hny2027-export 2>/dev/null || true

                    docker create \
                      --name hny2027-export \
                      hny2027-web

                    docker start -a hny2027-export

                    docker cp hny2027-export:/out/. dist/

                    docker rm hny2027-export

                    ls -lh dist/

                    test -f dist/index.html
                    test -f dist/hny2027.js
                    test -f dist/hny2027.wasm
                '''
            }
        }
    }

    post {
        always {
            sh 'docker rm -f hny2027-export 2>/dev/null || true'
        }

        success {
            echo 'WebAssembly build completed successfully!'
        }

        failure {
            echo 'Build failed. Check the Jenkins console output.'
        }
    }
}


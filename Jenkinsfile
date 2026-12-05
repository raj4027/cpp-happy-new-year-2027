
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

        stage('Deploy to Vercel') {
            steps {
                withCredentials([
                    string(
                        credentialsId: 'vercel-token-id',
                        variable: 'vercel-token-id'
                    ),
                    string(
                        credentialsId: 'vercel-team-id',
                        variable: 'vercel-team-id'
                    ),
                    string(
                        credentialsId: 'vercel-project-id',
                        variable: 'vercel-project-id'
                    )
                ]) {
                    sh '''
                        set -eu
                        set +x

                        npx --yes vercel@68.6.0 deploy dist \
                            --prod \
                            --yes \
                            --token="$VERCEL_TOKEN"
                    '''
                }
            }
        }
    }

    post {
        always {
            sh 'docker rm -f hny2027-export 2>/dev/null || true'
        }

        success {
            echo 'WebAssembly build and Vercel deployment completed successfully!'
        }

        failure {
            echo 'Pipeline failed. Check the Jenkins console output.'
        }
    }
}